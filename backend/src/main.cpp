#include "crow.h"
#include "nlohmann/json.hpp"
#include <iostream>
#include <string>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <vector>

#include "auth_service.h"
#include "user_service.h"
#include "repositories/user_repository.h"
#include "product_service.h"
#include "medicine_service.h"
#include "batch_service.h"
#include "inventory_service.h"
#include "expiry_service.h"
#include "repositories/product_repository.h"
#include "repositories/order_repository.h"
#include "repositories/repository_interfaces.h"
#include "repositories/sqlite_database.h"
#include "repositories/sqlite_repositories.h"
#include "prescription_service.h"
#include "order_service.h"
#include "security/jwt_handler.h"
#include "security/rate_limiter.h"
#include "security/cors_middleware.h"
#include "security/security_headers.h"
#include "security/request_logger.h"
#include "security/structured_logger.h"
#include "app_types.h"

using json = nlohmann::json;
namespace fs = std::filesystem;

// Helper for C++17 string ends_with
inline bool ends_with(const std::string& str, const std::string& suffix) {
    if (str.length() < suffix.length()) return false;
    return str.compare(str.length() - suffix.length(), suffix.length(), suffix) == 0;
}

void setupPrescriptionRoutes(MediFindApp& app, PrescriptionService& rxService);

// Configuration from environment
struct AppConfig {
    std::string jwtSecret;
    std::string jwtIssuer;
    int accessTokenTTL;
    int refreshTokenTTL;
    std::vector<std::string> corsOrigins;
    bool isProduction;
    std::string logLevel;
    int port;
    std::string dbPath;

    static AppConfig fromEnv() {
        AppConfig cfg;
        cfg.jwtSecret = getEnv("JWT_SECRET", "dev-secret-change-in-production-min-32-chars");
        cfg.jwtIssuer = getEnv("JWT_ISSUER", "medifind");
        cfg.accessTokenTTL = std::stoi(getEnv("ACCESS_TOKEN_TTL", "900"));      // 15 min
        cfg.refreshTokenTTL = std::stoi(getEnv("REFRESH_TOKEN_TTL", "604800")); // 7 days
        cfg.corsOrigins = parseOrigins(getEnv("CORS_ORIGINS", ""));
        cfg.isProduction = getEnv("ENVIRONMENT", "development") == "production";
        cfg.logLevel = getEnv("LOG_LEVEL", "info");
        cfg.port = std::stoi(getEnv("PORT", "8080"));
        cfg.dbPath = getEnv("DB_PATH", "data/medifind.db");
        return cfg;
    }

private:
    static std::string getEnv(const std::string& key, const std::string& defaultValue) {
        const char* val = std::getenv(key.c_str());
        return val ? val : defaultValue;
    }

    static std::vector<std::string> parseOrigins(const std::string& origins) {
        std::vector<std::string> result;
        if (origins.empty()) return result;
        std::stringstream ss(origins);
        std::string item;
        while (std::getline(ss, item, ',')) {
            item.erase(0, item.find_first_not_of(" \t"));
            item.erase(item.find_last_not_of(" \t") + 1);
            if (!item.empty()) result.push_back(item);
        }
        return result;
    }
};

inline crow::response ok_response(const json& body) {
    return crow::response(200, body.dump());
}

inline crow::response created_response(const json& body) {
    return crow::response(201, body.dump());
}

inline crow::response bad_request(const std::string& message) {
    json body;
    body["error"] = message;
    return crow::response(400, body.dump());
}

inline crow::response not_found(const std::string& message) {
    json body;
    body["error"] = message;
    return crow::response(404, body.dump());
}

inline crow::response server_error(const std::string& message) {
    json body;
    body["error"] = message;
    return crow::response(500, body.dump());
}

inline crow::response unauthorized(const std::string& message = "Authentication required") {
    json body;
    body["error"] = message;
    return crow::response(401, body.dump());
}

inline crow::response forbidden(const std::string& message = "Insufficient permissions") {
    json body;
    body["error"] = message;
    return crow::response(403, body.dump());
}

inline crow::response too_many_requests(const std::string& message = "Rate limit exceeded", int retryAfter = 60) {
    json body;
    body["error"] = message;
    crow::response res(429, body.dump());
    res.set_header("Retry-After", std::to_string(retryAfter));
    return res;
}

void setupAuthRoutes(MediFindApp& app, AuthService& authService, UserService& userService);
void setupProductRoutes(MediFindApp& app, ProductService& productService,
                        MedicineService& medicineService, BatchService& batchService,
                        InventoryService& inventoryService, ExpiryService& expiryService,
                        IAuditRepository& auditRepo);
void setupOrderRoutes(MediFindApp& app, OrderService& orderService,
                      ProductService& productService, InventoryService& inventoryService,
                      ExpiryService& expiryService, PrescriptionService& rxService);

// Rate limiters - very high limits for testing
RateLimiter authLoginLimiter(RateLimitConfig{10000, std::chrono::minutes(1), "auth:login:"});
RateLimiter authRegisterLimiter(RateLimitConfig{10000, std::chrono::minutes(1), "auth:register:"});
RateLimiter authRefreshLimiter(RateLimitConfig{10000, std::chrono::minutes(1), "auth:refresh:"});
RateLimiter apiGeneralLimiter(RateLimitPresets::API_GENERAL);
RateLimiter apiSearchLimiter(RateLimitPresets::API_SEARCH);
RateLimiter apiOrdersLimiter(RateLimitPresets::API_ORDERS);

// Helper to get client identifier for rate limiting
std::string getClientIdentifier(const crow::request& req) {
    auto forwarded = req.get_header_value("X-Forwarded-For");
    if (!forwarded.empty()) {
        size_t comma = forwarded.find(',');
        if (comma != std::string::npos) forwarded = forwarded.substr(0, comma);
        return forwarded;
    }
    return req.remote_ip_address;
}

// Rate limit middleware wrapper
template<typename Limiter>
auto makeRateLimitMiddleware(Limiter& limiter) {
    return [&](const crow::request& req, crow::response& res) {
        auto identifier = getClientIdentifier(req);
        auto result = limiter.check(identifier);
        res.set_header("X-Rate-Limit-Limit", std::to_string(limiter.getMaxRequests()));
        res.set_header("X-Rate-Limit-Remaining", std::to_string(result.remaining));
        res.set_header("X-Rate-Limit-Reset", std::to_string(result.resetSeconds));
        if (!result.allowed) {
            res = too_many_requests("Rate limit exceeded", result.resetSeconds);
            res.end();
            return false;
        }
        return true;
    };
}

static std::string currentTimeIso() {
    auto now = std::chrono::system_clock::now();
    auto timeT = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&timeT), "%Y-%m-%dT%H:%M:%SZ");
    return oss.str();
}

// Seed sample products and batches with real Indian medicine prices (INR)
void seedSampleData(ProductService& productService, BatchService& batchService) {
    // ============ PRESCRIPTION MEDICINES (Red badge) ============
    
    // Antibiotics
    int p1 = productService.createProduct(
        "Amoxicillin 500mg", "Cipla", ProductCategory::Medicine,
        "Cipla Ltd", "500mg", "Capsule", true,
        "Broad-spectrum antibiotic for bacterial infections. Complete the full course.", "/images/products/rx-bottle.svg", "Bacterial infections (respiratory, urinary, skin, ear)", "Take 500mg every 8 hours for 7-10 days with food.", "Adults and children >3 months", "Infants <3 months", "rx", "Patients with bacterial infections requiring antibiotic therapy", "Penicillin allergy, mononucleosis, severe kidney disease", "B", "Compatible", "Dose adjustment in severe renal impairment", "Use with caution in liver disease", "May reduce efficacy of oral contraceptives; interacts with allopurinol, methotrexate", "Diarrhea, nausea, rash, allergic reactions", "Store at room temperature. Keep dry.");
    int p2 = productService.createProduct(
        "Azithromycin 500mg", "Zydus", ProductCategory::Medicine,
        "Zydus Cadila", "500mg", "Tablet", true,
        "Macrolide antibiotic for respiratory and skin infections. 3-day course.", "/images/products/rx-bottle.svg", "Respiratory infections, skin infections, STDs", "500mg once daily for 3 days, 1 hour before or 2 hours after food.", "Adults and children >6 months", "Infants <6 months, severe liver disease", "rx", "Patients with macrolide-susceptible infections", "Macrolide allergy, prolonged QT, severe liver impairment", "B", "Compatible", "No adjustment needed", "Use with caution", "Antacids reduce absorption; warfarin, digoxin, statins interactions", "GI upset, diarrhea, QT prolongation (rare)", "Store below 30C. Protect from moisture.");
    int p3 = productService.createProduct(
        "Cefixime 200mg", "Sun Pharma", ProductCategory::Medicine,
        "Sun Pharmaceutical", "200mg", "Tablet", true,
        "Third-generation cephalosporin for UTI and respiratory infections.", "/images/products/rx-bottle.svg", "UTI, respiratory infections, gonorrhea", "200mg twice daily or 400mg once daily for 7-14 days.", "Adults and children >6 months", "Infants <6 months, severe renal impairment", "rx", "Patients with susceptible bacterial infections", "Cephalosporin/penicillin allergy, severe renal impairment", "B", "Compatible", "Dose adjust if CrCl <20 mL/min", "Safe", "May increase INR with warfarin; reduce typhoid vaccine efficacy", "Diarrhea, nausea, headache, allergic reactions", "Store at room temperature. Keep dry.");
    int p4 = productService.createProduct(
        "Levofloxacin 500mg", "Dr Reddy's", ProductCategory::Medicine,
        "Dr Reddy's Laboratories", "500mg", "Tablet", true,
        "Fluoroquinolone antibiotic for severe bacterial infections.", "/images/products/rx-bottle.svg", "Severe bacterial infections (respiratory, urinary, skin)", "500mg once daily for 7-14 days. Take 2h before/after antacids.", "Adults 18+", "Children <18, pregnancy, epilepsy, QT prolongation", "rx", "Adults with severe bacterial infections", "Fluoroquinolone allergy, epilepsy, QT prolongation, tendon disorders", "C", "Contraindicated", "Dose adjust in renal impairment", "Use with caution", "Increases QT with antiarrhythmics; NSAIDs increase seizure risk; antacids reduce absorption", "Tendonitis, QT prolongation, CNS effects, photosensitivity", "Store below 30C");
    
    // Chronic Disease - Diabetes
    int p5 = productService.createProduct(
        "Metformin 500mg", "USV", ProductCategory::Medicine,
        "USV Private Limited", "500mg", "Tablet", true,
        "First-line medication for Type 2 Diabetes. Take with meals.", "/images/products/rx-bottle.svg", "Type 2 Diabetes mellitus, PCOS", "Start 500mg twice daily with meals, titrate up to 2000mg/day.", "Adults 18+", "Children <10 years", "rx", "Type 2 diabetics, PCOS patients with insulin resistance", "Severe renal impairment (eGFR<30), acute heart failure, lactic acidosis risk, pregnancy (use insulin)", "B", "Compatible", "Contraindicated if eGFR<30; dose adjust 30-45", "Safe", "Cimetidine, contrast dye, alcohol increase lactic acidosis risk", "GI upset (diarrhea, nausea), B12 deficiency long-term, lactic acidosis (rare)", "Store at room temperature");
    int p6 = productService.createProduct(
        "Glimepiride 2mg", "Sun Pharma", ProductCategory::Medicine,
        "Sun Pharmaceutical", "2mg", "Tablet", true,
        "Sulfonylurea for Type 2 Diabetes. Monitor blood sugar regularly.", "/images/products/rx-bottle.svg", "Type 2 Diabetes when diet/exercise/metformin insufficient", "Start 1-2mg once daily with breakfast, max 8mg/day.", "Adults 18+", "Children, type 1 diabetes, DKA", "rx", "Type 2 diabetics needing sulfonylurea", "Type 1 diabetes, DKA, severe hepatic/renal impairment, pregnancy", "C", "Contraindicated", "Start low (0.5mg), monitor for hypoglycemia", "Safe", "NSAIDs, beta-blockers, alcohol increase hypoglycemia risk; miconazole increases effect", "Hypoglycemia, weight gain, nausea, allergic reactions", "Store at room temperature");
    int p7 = productService.createProduct(
        "Sitagliptin 100mg", "Merck", ProductCategory::Medicine,
        "Merck Sharp & Dohme", "100mg", "Tablet", true,
        "DPP-4 inhibitor for Type 2 Diabetes. Once daily dosing.", "/images/products/rx-bottle.svg", "Type 2 Diabetes as monotherapy or add-on therapy", "100mg once daily, dose adjust to 50mg if eGFR 30-50, 25mg if <30.", "Adults 18+", "Children <18", "rx", "Type 2 diabetics needing DPP-4 inhibitor, renal impairment", "Type 1 diabetes, DKA, hypersensitivity to sitagliptin", "B", "Compatible", "Dose adjust: 50mg if eGFR 30-50, 25mg if <30", "Safe", "No major interactions; digoxin levels may increase slightly", "Upper respiratory infection, headache, pancreatitis (rare)", "Store at room temperature");
    
    // Chronic Disease - Hypertension
    int p8 = productService.createProduct(
        "Amlodipine 5mg", "Cipla", ProductCategory::Medicine,
        "Cipla Ltd", "5mg", "Tablet", true,
        "Calcium channel blocker for high blood pressure. Once daily.", "/images/products/rx-bottle.svg", "Hypertension, chronic stable angina", "5mg once daily, max 10mg/day. Can take with/without food.", "Adults 18+", "Severe aortic stenosis, cardiogenic shock, pregnancy", "rx", "Hypertensive patients, angina patients", "Severe aortic stenosis, cardiogenic shock, severe hypotension", "C", "Contraindicated", "No adjustment needed", "Use with caution", "Simvastatin dose limit 20mg; grapefruit juice increases levels", "Peripheral edema, dizziness, flushing, palpitations", "Store at room temperature");
    int p9 = productService.createProduct(
        "Telmisartan 40mg", "Torrent", ProductCategory::Medicine,
        "Torrent Pharmaceuticals", "40mg", "Tablet", true,
        "ARB for hypertension. Protects kidneys in diabetes.", "/images/products/rx-bottle.svg", "Hypertension, cardiovascular risk reduction", "40mg once daily, max 80mg/day. With/without food.", "Adults 18+", "Pregnancy, bilateral renal artery stenosis, severe liver disease", "rx", "Hypertensives, diabetics with proteinuria, CV risk reduction", "Pregnancy, bilateral renal artery stenosis, severe hepatic impairment", "D", "Contraindicated", "No adjustment needed", "Contraindicated in severe hepatic impairment", "Potassium supplements, K-sparing diuretics, lithium, NSAIDs", "Dizziness, hyperkalemia, hypotension, upper respiratory infection", "Store at room temperature");
    int p10 = productService.createProduct(
        "Metoprolol 50mg", "Lupin", ProductCategory::Medicine,
        "Lupin Limited", "50mg", "Tablet", true,
        "Beta-blocker for hypertension and heart conditions.", "/images/products/rx-bottle.svg", "Hypertension, angina, heart failure, post-MI", "50mg twice daily, max 200mg/day. With/after food.", "Adults 18+", "Severe bradycardia, heart block, cardiogenic shock, severe asthma", "rx", "Hypertensives, angina, heart failure, post-MI patients", "Severe bradycardia, heart block >1st degree, cardiogenic shock, decompensated HF, severe asthma", "C", "Compatible", "No adjustment needed", "Use with caution", "Verapamil/diltiazem (bradycardia); digoxin; insulin (mask hypoglycemia); CYP2D6 inhibitors", "Fatigue, bradycardia, hypotension, depression, bronchospasm", "Store at room temperature");
    
    // Chronic Disease - Thyroid
    int p11 = productService.createProduct(
        "Thyroxine 75mcg", "Abbott", ProductCategory::Medicine,
        "Abbott Healthcare", "75mcg", "Tablet", true,
        "Levothyroxine for hypothyroidism. Take empty stomach morning.", "/images/products/rx-bottle.svg", "Hypothyroidism, TSH suppression in thyroid cancer", "75mcg once daily empty stomach 30-60 min before breakfast.", "Adults and children (dose by weight/age)", "Uncorrected adrenal insufficiency, thyrotoxicosis", "rx", "Hypothyroid patients, post-thyroidectomy", "Uncorrected adrenal insufficiency, acute MI, thyrotoxicosis", "A", "Compatible", "No adjustment; monitor TSH", "No adjustment; monitor TSH", "Antacids, calcium, iron, PPIs reduce absorption; warfarin effect increased", "Tachycardia, insomnia, weight loss, tremor, osteoporosis (overdose)", "Store at room temperature. Protect from light/moisture.");
    int p12 = productService.createProduct(
        "Thyroxine 100mcg", "Abbott", ProductCategory::Medicine,
        "Abbott Healthcare", "100mcg", "Tablet", true,
        "Levothyroxine for hypothyroidism. Take empty stomach morning.", "/images/products/rx-bottle.svg", "Hypothyroidism, TSH suppression in thyroid cancer", "100mcg once daily empty stomach 30-60 min before breakfast.", "Adults and children (dose by weight/age)", "Uncorrected adrenal insufficiency, thyrotoxicosis", "rx", "Hypothyroid patients requiring higher dose", "Uncorrected adrenal insufficiency, acute MI, thyrotoxicosis", "A", "Compatible", "No adjustment; monitor TSH", "No adjustment; monitor TSH", "Antacids, calcium, iron, PPIs reduce absorption; warfarin effect increased", "Tachycardia, insomnia, weight loss, tremor, osteoporosis (overdose)", "Store at room temperature. Protect from light/moisture.");
    
    // Respiratory - Asthma/COPD
    int p13 = productService.createProduct(
        "Salbutamol Inhaler 100mcg", "Cipla", ProductCategory::Medicine,
        "Cipla Ltd", "100mcg", "Inhaler", true,
        "Reliever inhaler for asthma/COPD. Keep with you always.", "/images/products/rx-bottle.svg", "Acute bronchospasm in asthma/COPD, exercise-induced bronchospasm", "1-2 puffs (100-200mcg) as needed, max 8 puffs/day. Use spacer.", "Adults and children >4 years", "Severe hypersensitivity to salbutamol", "rx", "Asthma/COPD patients for rescue relief", "Hypersensitivity to salbutamol or excipients", "C", "Compatible", "No adjustment needed", "No adjustment needed", "Beta-blockers (antagonize effect); diuretics (hypokalemia); MAOIs/TCAs", "Tremor, tachycardia, headache, hypokalemia (high doses)", "Store below 30C. Do not puncture/incinerate canister.");
    int p14 = productService.createProduct(
        "Formoterol+Budesonide 400/6mcg", "Lupin", ProductCategory::Medicine,
        "Lupin Limited", "400/6mcg", "Inhaler", true,
        "Combination inhaler for asthma maintenance. Use daily.", "/images/products/rx-bottle.svg", "Asthma maintenance, COPD maintenance", "1-2 inhalations twice daily (morning/evening). Rinse mouth after.", "Adults and adolescents >12 years", "Children <12, acute bronchospasm (not a reliever)", "rx", "Asthma/COPD patients needing combination maintenance therapy", "Hypersensitivity to formoterol/budesonide, acute bronchospasm", "C", "Compatible", "No adjustment needed", "No adjustment needed", "Beta-blockers, diuretics, MAOIs, TCAs, CYP3A4 inhibitors (ketoconazole)", "Oral thrush, hoarseness, headache, tremor, pneumonia risk (COPD)", "Store below 30C. Do not puncture/incinerate.");
    
    // Cardiac
    int p15 = productService.createProduct(
        "Atorvastatin 20mg", "Sun Pharma", ProductCategory::Medicine,
        "Sun Pharmaceutical", "20mg", "Tablet", true,
        "Statin for high cholesterol. Take at bedtime.", "/images/products/rx-bottle.svg", "High cholesterol, cardiovascular risk reduction, familial hypercholesterolemia", "20mg once daily at bedtime. Max 80mg/day.", "Adults 18+, children >10 (heterozygous FH)", "Active liver disease, pregnancy, breastfeeding", "rx", "Patients with hypercholesterolemia, high CV risk", "Active liver disease, pregnancy, breastfeeding, hypersensitivity", "X", "Contraindicated", "No adjustment needed", "Contraindicated in active liver disease", "CYP3A4 inhibitors (clarithromycin, itraconazole); grapefruit; warfarin; fenofibrate", "Myalgia, elevated LFTs, diabetes risk, rhabdomyolysis (rare)", "Store at room temperature");
    int p16 = productService.createProduct(
        "Clopidogrel 75mg", "Torrent", ProductCategory::Medicine,
        "Torrent Pharmaceuticals", "75mg", "Tablet", true,
        "Antiplatelet for heart attack/stroke prevention.", "/images/products/rx-bottle.svg", "ACS, post-MI, stroke, PAD, post-PCI stent", "75mg once daily. Loading dose 300-600mg if acute.", "Adults 18+", "Active pathological bleeding, severe liver disease", "rx", "Post-stent, post-MI, stroke, PAD patients", "Active bleeding, severe hepatic impairment, hypersensitivity", "B", "Contraindicated", "No adjustment needed", "Contraindicated in severe hepatic impairment", "PPIs (omeprazole reduce effect); NSAIDs, anticoagulants (bleeding)", "Bleeding, bruising, diarrhea, TTP (rare)", "Store at room temperature");
    
    // Gastric
    int p17 = productService.createProduct(
        "Pantoprazole 40mg", "Aristo", ProductCategory::Medicine,
        "Aristo Pharmaceuticals", "40mg", "Tablet", true,
        "Proton pump inhibitor for acid reflux/GERD. Before breakfast.", "/images/products/rx-bottle.svg", "GERD, erosive esophagitis, H. pylori eradication, Zollinger-Ellison", "40mg once daily before breakfast. 14-day course for H. pylori.", "Adults 18+", "Hypersensitivity to PPIs", "rx", "GERD, ulcer, H. pylori patients", "Hypersensitivity to pantoprazole or substituted benzimidazoles", "B", "Compatible", "No adjustment needed", "No adjustment needed", "Reduces absorption of ketoconazole, atazanavir; increases methotrexate", "Headache, diarrhea, nausea, abdominal pain, B12 deficiency (long-term)", "Store at room temperature");
    
    // ============ OTC MEDICINES (No prescription) ============
    
    // Pain/Fever
    int p18 = productService.createProduct(
        "Paracetamol 500mg", "GSK", ProductCategory::Medicine,
        "GlaxoSmithKline", "500mg", "Tablet", false,
        "Safe pain reliever and fever reducer. Max 4g/day.", "/images/products/blister-tablet.svg", "Pain, fever, headache, body aches", "500mg every 4-6 hours, max 4g/day. With/without food.", "Adults and children >2 years (dose by weight)", "Severe liver disease, alcohol dependence", "otc", "General population for pain/fever", "Severe liver disease, alcohol dependence, G6PD deficiency", "B", "Compatible", "No adjustment", "Use with caution", "Warfarin (increases INR), alcohol increases hepatotoxicity", "Rare: hepatotoxicity at high doses, rash", "Store below 30C");
    int p19 = productService.createProduct(
        "Paracetamol 650mg", "Crocin", ProductCategory::Medicine,
        "GSK Consumer Healthcare", "650mg", "Tablet", false,
        "Higher strength for severe pain/fever. Extended release.", "/images/products/blister-tablet.svg", "Severe pain, high fever, post-operative pain", "650mg every 6-8 hours, max 3.9g/day. With food.", "Adults and children >12 years", "Children <12 years, severe liver disease", "otc", "Adults with severe pain/fever", "Severe liver disease, alcohol dependence, children <12", "B", "Compatible", "No adjustment", "Use with caution", "Warfarin (increases INR), alcohol increases hepatotoxicity", "Rare: hepatotoxicity at high doses, rash", "Store below 30C");
    int p20 = productService.createProduct(
        "Ibuprofen 400mg", "Cipla", ProductCategory::Medicine,
        "Cipla Ltd", "400mg", "Tablet", false,
        "NSAID for pain, inflammation, fever. Take with food.", "/images/products/blister-tablet.svg", "Pain, inflammation, fever, dysmenorrhea", "400mg every 6-8 hours with food, max 1.2g/day OTC.", "Adults and children >6 months (dose by weight)", "Active GI bleed, severe heart failure, severe renal/hepatic impairment, pregnancy 3rd trimester", "otc", "Adults with pain/inflammation/fever", "Active GI bleed, severe HF, severe renal/hepatic impairment, 3rd trimester pregnancy", "B", "Contraindicated", "Use lowest dose shortest duration", "Use with caution", "Warfarin (bleeding risk), ACEi (renal), lithium, methotrexate, other NSAIDs", "GI upset, ulcer, renal impairment, cardiovascular events", "Store below 30C");
    int p21 = productService.createProduct(
        "Diclofenac 50mg", "Novartis", ProductCategory::Medicine,
        "Novartis India", "50mg", "Tablet", false,
        "Stronger NSAID for arthritis and severe pain.", "/images/products/blister-tablet.svg", "Osteoarthritis, rheumatoid arthritis, ankylosing spondylitis, acute gout", "50mg 2-3 times daily with food, max 150mg/day.", "Adults 18+", "GI bleed, severe HF, renal/hepatic impairment, pregnancy, children", "otc", "Arthritis patients, acute gout", "Active GI bleed, severe HF, renal/hepatic impairment, pregnancy, children <14", "C", "Contraindicated", "Use lowest dose shortest duration", "Contraindicated in severe hepatic impairment", "Warfarin (bleeding risk), ACEi (renal), lithium, methotrexate, other NSAIDs", "GI upset, ulcer, renal impairment, cardiovascular events", "Store below 30C");
    
    // Allergy
    int p22 = productService.createProduct(
        "Cetirizine 10mg", "Cipla", ProductCategory::Medicine,
        "Cipla Ltd", "10mg", "Tablet", false,
        "Non-drowsy antihistamine for allergies. Once daily.", "/images/products/blister-tablet.svg", "Allergic rhinitis, urticaria, allergic conjunctivitis", "10mg once daily. Can take with/without food.", "Adults and children >2 years", "Severe renal impairment (CrCl<10), children <2 years", "otc", "Allergy patients (seasonal/perennial), chronic urticaria", "Severe renal impairment (CrCl<10), hypersensitivity to cetirizine/hydroxyzine", "B", "Compatible", "Dose adjust: 5mg if CrCl<10", "Safe", "Theophylline (reduces clearance); alcohol (additive sedation)", "Somnolence (10%), dry mouth, headache, fatigue", "Store at room temperature");
    int p23 = productService.createProduct(
        "Levocetirizine 5mg", "Glenmark", ProductCategory::Medicine,
        "Glenmark Pharmaceuticals", "5mg", "Tablet", false,
        "More potent antihistamine. Less drowsiness.", "/images/products/blister-tablet.svg", "Allergic rhinitis, chronic urticaria", "5mg once daily in evening. With/without food.", "Adults and children >6 years", "Severe renal impairment (CrCl<10), children <6 years", "otc", "Allergy patients needing potent antihistamine", "Severe renal impairment (CrCl<10), hypersensitivity to levocetirizine/cetirizine", "B", "Compatible", "Dose adjust: 2.5mg if CrCl<10", "Safe", "Ritonavir, theophylline; alcohol (additive sedation)", "Somnolence, dry mouth, headache, fatigue, nasopharyngitis", "Store at room temperature");
    int p24 = productService.createProduct(
        "Fexofenadine 120mg", "Sanofi", ProductCategory::Medicine,
        "Sanofi India", "120mg", "Tablet", false,
        "Non-sedating antihistamine. 24-hour relief.", "/images/products/blister-tablet.svg", "Seasonal allergic rhinitis, chronic idiopathic urticaria", "120mg once daily with water. Do not take with fruit juice.", "Adults and children >12 years", "Severe renal impairment, children <12 years", "otc", "Allergy patients needing non-sedating antihistamine", "Severe renal impairment, hypersensitivity to fexofenadine", "C", "Contraindicated", "Dose adjust in severe renal impairment", "Safe", "Antacids (reduce absorption); ketoconazole, erythromycin (increase levels)", "Headache, nausea, dizziness, dysmenorrhea", "Store at room temperature");
    
    // Gastric OTC
    int p25 = productService.createProduct(
        "Ranitidine 150mg", "J B Chemicals", ProductCategory::Medicine,
        "J B Chemicals", "150mg", "Tablet", false,
        "H2 blocker for acidity and heartburn.", "/images/products/blister-tablet.svg", "Heartburn, acid indigestion, GERD, ulcer prevention", "150mg twice daily or 300mg at bedtime. With/without food.", "Adults 18+", "Severe renal impairment (CrCl<50), porphyria", "otc", "Adults with occasional heartburn/acidity", "Severe renal impairment, porphyria, hypersensitivity to ranitidine", "B", "Compatible", "Dose reduce to 150mg/day if CrCl<50", "Use with caution", "Reduces absorption of ketoconazole, atazanavir; may affect CYP450", "Headache, diarrhea, constipation, dizziness", "Store at room temperature");
    int p26 = productService.createProduct(
        "Omeprazole 20mg", "Dr Reddy's", ProductCategory::Medicine,
        "Dr Reddy's Laboratories", "20mg", "Capsule", false,
        "OTC PPI for frequent heartburn. 14-day course.", "/images/products/blister-tablet.svg", "Frequent heartburn (2+ days/week), GERD", "20mg once daily before breakfast for 14 days. Not for immediate relief.", "Adults 18+", "Hypersensitivity to PPIs, children <18", "otc", "Adults with frequent heartburn", "Hypersensitivity to omeprazole/benzimidazoles, concurrent rilpivirine", "C", "Compatible", "No adjustment needed", "No adjustment needed", "Clopidogrel (reduced activation); ketoconazole, atazanavir (reduced absorption); warfarin", "Headache, abdominal pain, nausea, diarrhea, B12 deficiency (long-term)", "Store at room temperature");
    
    // Cold/Cough
    int p27 = productService.createProduct(
        "Cough Syrup 100ml (Dry)", "Dabur", ProductCategory::Medicine,
        "Dabur India", "100ml", "Syrup", false,
        "Herbal dry cough suppressant with tulsi and honey.", "/images/products/rx-bottle.svg", "Dry, irritating cough, throat irritation", "10ml (2 tsp) 3-4 times daily. Shake well before use.", "Adults and children >6 years", "Children <6 years, productive cough, chronic cough", "otc", "Adults/children with dry cough", "Children <6, productive cough, chronic cough >2 weeks, hypersensitivity", "C", "Compatible", "No adjustment needed", "No adjustment needed", "Alcohol (additive sedation); MAOIs", "Drowsiness, nausea, dizziness", "Store below 30C. Use within 1 month of opening.");
    int p28 = productService.createProduct(
        "Cough Syrup 100ml (Wet)", "Benadryl", ProductCategory::Medicine,
        "Johnson & Johnson", "100ml", "Syrup", false,
        "Expectorant for chesty cough with phlegm.", "/images/products/rx-bottle.svg", "Chesty cough with phlegm, productive cough", "10ml (2 tsp) 3-4 times daily. Drink plenty of fluids.", "Adults and children >6 years", "Children <6 years, dry cough, chronic cough", "otc", "Adults/children with productive cough", "Children <6, dry cough, chronic cough >2 weeks, hypersensitivity", "C", "Compatible", "No adjustment needed", "No adjustment needed", "Alcohol (additive sedation); MAOIs", "Nausea, vomiting, stomach upset, dizziness", "Store below 30C. Use within 1 month of opening.");
    
    // Vitamins/Supplements
    int p29 = productService.createProduct(
        "Vitamin D3 60000 IU", "Cadila", ProductCategory::Medicine,
        "Cadila Healthcare", "60000 IU", "Capsule", false,
        "Weekly dose for Vitamin D deficiency. With milk.", "/images/products/blister-tablet.svg", "Vitamin D deficiency, osteoporosis, rickets prevention", "60,000 IU once weekly for 8 weeks, then monthly. With milk/food.", "Adults and children >12 years (dose adjusted)", "Hypercalcemia, hypervitaminosis D, sarcoidosis, kidney stones", "otc", "Vitamin D deficient patients, osteoporosis, elderly", "Hypercalcemia, hypervitaminosis D, sarcoidosis, severe renal impairment", "C", "Compatible", "Use with caution; monitor calcium", "Use with caution", "Thiazides (hypercalcemia); digoxin (toxicity); anticonvulsants (increase metabolism)", "Rare: hypercalcemia (nausea, vomiting, weakness), kidney stones", "Store at room temperature. Protect from light.");
    int p30 = productService.createProduct(
        "Calcium 500mg + D3 250 IU", "Alkem", ProductCategory::Medicine,
        "Alkem Laboratories", "500mg+250IU", "Tablet", false,
        "Bone health supplement. Twice daily after meals.", "/images/products/blister-tablet.svg", "Osteoporosis, osteopenia, calcium/vitamin D deficiency", "1 tablet twice daily after meals.", "Adults 50+, postmenopausal women, elderly", "Hypercalcemia, kidney stones, severe renal impairment", "otc", "Postmenopausal women, elderly, osteoporosis patients", "Hypercalcemia, hypercalciuria, severe renal impairment, sarcoidosis", "B", "Compatible", "Contraindicated in severe renal impairment", "Safe", "Thiazides (hypercalcemia); tetracyclines, quinolones (reduced absorption); bisphosphonates", "Constipation, bloating, gas, kidney stones (long-term high dose)", "Store at room temperature");
    int p31 = productService.createProduct(
        "Multivitamin + Minerals", "Meyer", ProductCategory::Medicine,
        "Meyer Organics", "", "Tablet", false,
        "Complete daily multivitamin with zinc and selenium.", "/images/products/nutrition-jar.svg", "Nutritional supplementation, deficiency prevention", "1 tablet daily with meal.", "Adults 18+", "Hypersensitivity to any component, iron overload disorders", "otc", "Adults with inadequate dietary intake, elderly", "Iron overload (hemochromatosis, thalassemia), hypersensitivity", "A", "Compatible", "No adjustment needed", "No adjustment needed", "Antacids, tetracyclines, quinolones (separate by 2h); warfarin (vit K)", "GI upset, nausea (take with food), dark stools (iron)", "Store at room temperature");
    
    // ============ HEALTHCARE PRODUCTS ============
    
    // Monitoring Devices
    int p32 = productService.createProduct(
        "Digital BP Monitor (Upper Arm)", "Omron", ProductCategory::Healthcare,
        "Omron Healthcare India", "", "", false,
        "Clinically validated automatic BP monitor. Memory for 2 users.", "/images/products/bp-monitor.svg", "Home blood pressure monitoring, hypertension management", "Sit quietly 5 min, place cuff on bare upper arm, press start.", "Adults 18+ (cuff size 22-42cm)", "Children (use pediatric cuff), severe arrhythmias", "otc", "Hypertensives, elderly, pregnant women, home monitoring", "Severe arrhythmias (may give inaccurate readings), children without pediatric cuff", "", "", "", "", "None (device)", "None (non-invasive)", "Store at room temperature. Avoid extreme temps/humidity. Check calibration yearly.");
    int p33 = productService.createProduct(
        "Digital BP Monitor (Wrist)", "Dr Morepen", ProductCategory::Healthcare,
        "Dr Morepen", "", "", false,
        "Compact wrist BP monitor. Portable for travel.", "/images/products/bp-monitor.svg", "Home blood pressure monitoring, travel", "Sit with elbow on table, wrist at heart level, press start.", "Adults 18+ (wrist circumference 13.5-21.5cm)", "Children, severe arrhythmias, peripheral vascular disease", "otc", "Travelers, elderly with arm mobility issues", "Severe arrhythmias, peripheral vascular disease, children", "", "", "", "", "None (device)", "None (non-invasive)", "Store at room temperature. Avoid extreme temps. Keep wrist at heart level during use.");
    int p34 = productService.createProduct(
        "Glucometer Kit with 50 Strips", "Accu-Chek", ProductCategory::Healthcare,
        "Roche Diabetes Care", "", "", false,
        "Accu-Chek Active with 50 strips and lancets. 5-sec results.", "/images/products/oximeter.svg", "Blood glucose monitoring for diabetes management", "Wash hands, insert strip, prick finger, apply blood, read result.", "Diabetics of all ages (adult supervision for children)", "Neonates (use neonatal strips), severe dehydration, shock", "otc", "Type 1/2 diabetics, gestational diabetes, pre-diabetics", "Neonates without appropriate strips, severe dehydration, shock", "", "", "", "", "None (device)", "Minor pain/bruising at puncture site", "Store at 10-40C. Keep strips in sealed vial. Check expiry.");
    int p35 = productService.createProduct(
        "Pulse Oximeter Fingertip", "Beurer", ProductCategory::Healthcare,
        "Beurer India", "", "", false,
        "Medical grade SpO2 and pulse rate monitor. LED display.", "/images/products/oximeter.svg", "SpO2 and pulse rate monitoring at home/clinic", "Insert finger, wait for reading. Keep hand still and warm.", "Adults and children >2 years (pediatric probe for infants)", "Severe anemia, carbon monoxide poisoning, nail polish/artificial nails", "otc", "COPD, asthma, heart failure, sleep apnea, COVID monitoring", "Severe anemia, CO poisoning, methemoglobinemia, poor perfusion", "", "", "", "", "None (device)", "None (non-invasive)", "Store at room temperature. Clean sensor with alcohol wipe. Replace batteries.");
    int p36 = productService.createProduct(
        "Digital Thermometer Infrared", "Omron", ProductCategory::Healthcare,
        "Omron Healthcare India", "", "", false,
        "Non-contact forehead thermometer. 1-second reading.", "/images/products/thermometer.svg", "Non-contact temperature screening for all ages", "Hold 3-5cm from forehead, press button, read in 1 second.", "All ages (ideal for infants/children)", "Sweaty forehead, drafts, direct sunlight (false readings)", "otc", "Families with children, clinics, workplaces", "Not for medical diagnosis of hypothermia/hyperthermia", "", "", "", "", "None (device)", "Sweat, hair, drafts, sunlight affect accuracy", "Store at room temperature. Clean lens with soft cloth.");
    
    // First Aid & Wound Care
    int p37 = productService.createProduct(
        "First Aid Kit Complete", "SafeCare", ProductCategory::Healthcare,
        "SafeCare Supplies", "", "", false,
        "200-piece kit: bandages, antiseptic, scissors, tape, guide.", "/images/products/first-aid-kit.svg", "Home, car, workplace, travel first aid", "Follow included guide for each item. Replace used items promptly.", "All ages (adult supervision for children)", "Allergies to specific components (latex, adhesives)", "otc", "Every household, car, workplace", "Allergies to specific components (latex, adhesives, antiseptics)", "", "", "", "", "Check expiry dates regularly; replace used items", "Minor cuts/scrapes from scissors/tweezers", "Store in cool dry place. Check every 6 months.");
    int p38 = productService.createProduct(
        "Adhesive Bandages 100pcs", "Hansaplast", ProductCategory::Healthcare,
        "Beiersdorf India", "", "", false,
        "Waterproof flexible fabric bandages. Sterile.", "/images/products/first-aid-kit.svg", "Minor cuts, scrapes, blisters", "Clean wound, dry skin, apply bandage. Change daily or when wet.", "All ages (adult supervision for children)", "Allergy to adhesives, latex", "otc", "Everyone for minor wound care", "Adhesive/latex allergy", "", "", "", "", "Remove gently to avoid skin trauma", "Mild skin irritation from adhesive", "Store in cool dry place.");
    int p39 = productService.createProduct(
        "Antiseptic Liquid 500ml", "Dettol", ProductCategory::Healthcare,
        "Reckitt Benckiser", "500ml", "Liquid", false,
        "Trusted antiseptic for wounds and disinfection.", "/images/products/first-aid-kit.svg", "Wound cleansing, surface disinfection, personal hygiene", "Wound: 1 capful in 100ml water. Surface: 2 capfuls in 1L water.", "All ages (dilute for children)", "Eczema, broken skin (undiluted), allergy to chloroxylenol", "otc", "General wound care, household disinfection", "Eczema, broken skin (undiluted), chloroxylenol allergy", "", "", "", "", "Inactivated by organic matter; do not mix with soaps/detergents", "Skin irritation if undiluted, allergic contact dermatitis", "Store below 30C. Keep away from children.");
    int p40 = productService.createProduct(
        "Antiseptic Cream 30g", "Savlon", ProductCategory::Healthcare,
        "ITC Limited", "30g", "Cream", false,
        "Antiseptic cream with chlorhexidine for cuts/burns.", "/images/products/blister-tablet.svg", "Minor cuts, burns, abrasions, insect bites", "Clean area, apply thin layer 2-3 times daily. Cover if needed.", "All ages (supervision for young children)", "Allergy to chlorhexidine/centrimide, deep wounds", "otc", "Minor wound care for all ages", "Allergy to chlorhexidine/centrimide, deep/puncture wounds", "", "", "", "", "Do not use with soap/other antiseptics", "Contact dermatitis, stinging on application", "Store below 30C. Do not freeze.");
    
    // Personal Care
    int p41 = productService.createProduct(
        "Hand Sanitizer 500ml (70% Alcohol)", "Lifebuoy", ProductCategory::Healthcare,
        "Hindustan Unilever", "500ml", "Gel", false,
        "WHO formulation with moisturizer. Kills 99.9% germs.", "/images/products/nutrition-jar.svg", "Hand hygiene when soap/water unavailable", "Apply coin-sized amount, rub 20 sec until dry. No water needed.", "Adults and children >2 years (supervision)", "Broken skin, eczema, alcohol allergy", "otc", "General public for hand hygiene", "Broken skin, eczema, alcohol allergy", "", "", "", "", "Flammable - keep away from fire/heat", "Dryness, irritation with frequent use", "Store in cool place. Keep away from fire.");
    int p42 = productService.createProduct(
        "Surgical Masks 50pcs (3-ply)", "Mediklin", ProductCategory::Healthcare,
        "Mediklin Healthcare", "", "", false,
        "BFE >98%. Comfortable ear loops. Nose clip.", "/images/products/first-aid-kit.svg", "Respiratory protection, infection control, pollution", "Cover nose/mouth, pinch nose clip, secure ear loops. Change every 4-8 hours.", "Adults and children >2 years (pediatric size)", "Severe respiratory distress, children <2 unsupervised", "otc", "General public, healthcare settings, travel", "Severe respiratory distress, children <2 unsupervised", "", "", "", "", "Single use only; do not reuse or wash", "Ear discomfort, skin irritation from prolonged wear", "Store in dry place. Check expiry.");
    int p43 = productService.createProduct(
        "N95 Respirator Mask 5pcs", "3M", ProductCategory::Healthcare,
        "3M India", "", "", false,
        "NIOSH approved N95. For high-risk environments.", "/images/products/first-aid-kit.svg");
    
    // Nutrition/Wellness
    int p44 = productService.createProduct(
        "Protein Powder 1kg (Whey)", "MuscleBlaze", ProductCategory::Healthcare,
        "HealthKart", "1kg", "Powder", false,
        "25g protein per scoop. BCAA enriched. Chocolate.", "/images/products/nutrition-jar.svg");
    int p45 = productService.createProduct(
        "Chyawanprash 500g", "Dabur", ProductCategory::Healthcare,
        "Dabur India", "500g", "Paste", false,
        "Classic Ayurvedic immunity booster. 40+ herbs.", "/images/products/nutrition-jar.svg");
    int p46 = productService.createProduct(
        "Honey Pure 500g", "Patanjali", ProductCategory::Healthcare,
        "Patanjali Ayurved", "500g", "Jar", false,
        "100% pure natural honey. Immunity and energy.", "/images/products/nutrition-jar.svg");
    
    // Women's Health
    int p47 = productService.createProduct(
        "Folic Acid 5mg", "Zydus", ProductCategory::Medicine,
        "Zydus Cadila", "5mg", "Tablet", false,
        "Essential for pregnancy planning. Pre-conception.", "/images/products/blister-tablet.svg");
    int p48 = productService.createProduct(
        "Iron + Folic Acid", "Emcure", ProductCategory::Medicine,
        "Emcure Pharmaceuticals", "", "Tablet", false,
        "For anemia prevention. During pregnancy.", "/images/products/blister-tablet.svg");
    
    // ============ CREATE BATCHES WITH REAL INDIAN PRICES (INR) ============
    // Format: createBatch(productId, mfgDate, expDate, purchasePrice, sellingPrice, qty, supplierId)
    
    // Prescription medicines - higher margins
    batchService.createBatch(p1, "2025-01-15", "2027-01-15", 85.00, 118.50, 200, 101);  // Amoxicillin 500mg
    batchService.createBatch(p2, "2025-02-01", "2027-02-01", 95.00, 142.00, 150, 102);  // Azithromycin
    batchService.createBatch(p3, "2025-01-20", "2027-01-20", 120.00, 185.00, 180, 103); // Cefixime
    batchService.createBatch(p4, "2025-03-01", "2027-03-01", 150.00, 220.00, 120, 104); // Levofloxacin
    
    batchService.createBatch(p5, "2025-01-10", "2027-01-10", 45.00, 68.00, 300, 105);  // Metformin 500mg
    batchService.createBatch(p6, "2025-02-15", "2027-02-15", 38.00, 58.00, 250, 106);  // Glimepiride
    batchService.createBatch(p7, "2025-03-01", "2027-03-01", 180.00, 285.00, 100, 107); // Sitagliptin
    
    batchService.createBatch(p8, "2025-01-25", "2027-01-25", 32.00, 52.00, 400, 108);  // Amlodipine
    batchService.createBatch(p9, "2025-02-20", "2027-02-20", 65.00, 98.00, 200, 109);  // Telmisartan
    batchService.createBatch(p10, "2025-03-10", "2027-03-10", 28.00, 45.00, 350, 110); // Metoprolol
    
    batchService.createBatch(p11, "2025-01-05", "2026-12-05", 42.00, 62.00, 180, 111); // Thyroxine 75
    batchService.createBatch(p12, "2025-02-01", "2027-01-01", 48.00, 72.00, 200, 112); // Thyroxine 100
    
    batchService.createBatch(p13, "2025-01-15", "2026-12-15", 145.00, 210.00, 120, 113); // Salbutamol inhaler
    batchService.createBatch(p14, "2025-02-01", "2027-01-01", 280.00, 395.00, 80, 114);  // Formoterol+Budesonide
    
    batchService.createBatch(p15, "2025-01-20", "2027-01-20", 55.00, 85.00, 250, 115);  // Atorvastatin
    batchService.createBatch(p16, "2025-02-10", "2027-02-10", 42.00, 68.00, 180, 116);  // Clopidogrel
    batchService.createBatch(p17, "2025-03-01", "2027-03-01", 38.00, 58.00, 220, 117);  // Pantoprazole
    
    // OTC Medicines
    batchService.createBatch(p18, "2025-01-01", "2027-12-01", 12.00, 18.50, 500, 118); // Paracetamol 500
    batchService.createBatch(p19, "2025-02-01", "2027-12-01", 18.00, 28.00, 400, 119); // Paracetamol 650
    batchService.createBatch(p20, "2025-01-15", "2027-12-15", 22.00, 35.00, 300, 120); // Ibuprofen
    batchService.createBatch(p21, "2025-02-20", "2027-08-20", 28.00, 42.00, 150, 121); // Diclofenac
    
    batchService.createBatch(p22, "2025-01-10", "2027-12-10", 18.00, 28.00, 400, 122); // Cetirizine
    batchService.createBatch(p23, "2025-02-01", "2027-12-01", 25.00, 38.00, 300, 123); // Levocetirizine
    batchService.createBatch(p24, "2025-03-01", "2028-02-01", 45.00, 68.00, 200, 124); // Fexofenadine
    
    batchService.createBatch(p25, "2025-01-01", "2027-06-01", 20.00, 32.00, 250, 125); // Ranitidine
    batchService.createBatch(p26, "2025-02-15", "2027-08-15", 35.00, 52.00, 180, 126); // Omeprazole 20
    
    batchService.createBatch(p27, "2025-02-01", "2026-12-01", 55.00, 85.00, 200, 127); // Cough syrup dry
    batchService.createBatch(p28, "2025-03-01", "2027-01-01", 62.00, 95.00, 150, 128); // Cough syrup wet
    
    batchService.createBatch(p29, "2025-01-01", "2026-12-01", 85.00, 135.00, 120, 129); // Vit D3
    batchService.createBatch(p30, "2025-02-01", "2027-01-01", 120.00, 185.00, 150, 130); // Calcium+D3
    batchService.createBatch(p31, "2025-03-01", "2028-02-01", 165.00, 245.00, 100, 131); // Multivitamin
    
    // Healthcare Devices
    batchService.createBatch(p32, "2025-01-01", "2029-01-01", 1850.00, 2499.00, 50, 132); // BP Monitor Omron
    batchService.createBatch(p33, "2025-02-01", "2029-02-01", 950.00, 1399.00, 80, 133); // BP Monitor Wrist
    batchService.createBatch(p34, "2025-01-01", "2027-01-01", 1200.00, 1699.00, 60, 134); // Glucometer
    batchService.createBatch(p35, "2025-02-01", "2028-02-01", 850.00, 1299.00, 100, 135); // Pulse Oximeter
    batchService.createBatch(p36, "2025-03-01", "2028-03-01", 1100.00, 1599.00, 70, 136); // IR Thermometer
    
    // First Aid
    batchService.createBatch(p37, "2025-01-01", "2028-01-01", 420.00, 699.00, 100, 137); // First Aid Kit
    batchService.createBatch(p38, "2025-02-01", "2028-02-01", 180.00, 299.00, 200, 138); // Bandages
    batchService.createBatch(p39, "2025-01-01", "2027-01-01", 85.00, 135.00, 300, 139); // Dettol 500ml
    batchService.createBatch(p40, "2025-02-15", "2027-08-15", 45.00, 72.00, 250, 140); // Savlon 30g
    
    // Personal Care
    batchService.createBatch(p41, "2025-01-01", "2027-01-01", 95.00, 145.00, 200, 141); // Sanitizer
    batchService.createBatch(p42, "2025-02-01", "2027-12-01", 120.00, 199.00, 150, 142); // Surgical masks
    batchService.createBatch(p43, "2025-03-01", "2028-02-01", 280.00, 449.00, 80, 143);  // N95 masks
    
    // Nutrition
    batchService.createBatch(p44, "2025-01-01", "2026-12-01", 1100.00, 1599.00, 60, 144); // Whey protein
    batchService.createBatch(p45, "2025-02-01", "2026-12-01", 180.00, 285.00, 120, 145); // Chyawanprash
    batchService.createBatch(p46, "2025-03-01", "2027-02-01", 220.00, 349.00, 100, 146); // Honey
    
    // Women's Health
    batchService.createBatch(p47, "2025-01-15", "2027-01-15", 15.00, 25.00, 400, 147); // Folic acid
    batchService.createBatch(p48, "2025-02-01", "2027-02-01", 35.00, 55.00, 300, 148); // Iron+Folic

    std::cout << "[seed] " << 48 << " products with real Indian prices (INR) created\n";
}

int main() {
    std::fprintf(stderr, "DEBUG: main() entered\n");
    std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    // Load configuration
    AppConfig config = AppConfig::fromEnv();

    // Initialize structured logger
    LogLevel logLevel = LogLevel::INFO;
    if (config.logLevel == "trace") logLevel = LogLevel::TRACE;
    else if (config.logLevel == "debug") logLevel = LogLevel::DEBUG;
    else if (config.logLevel == "warn") logLevel = LogLevel::WARN;
    else if (config.logLevel == "error") logLevel = LogLevel::ERR;

    StructuredLogger logger("medifind-backend", logLevel, config.isProduction, "");
    auto& log = getLogger(); // Initialize global logger

    log.info("main", "Starting MediFind backend", {
        {"version", "1.0.0"},
        {"environment", config.isProduction ? "production" : "development"},
        {"port", config.port}
    });

    // Repositories (SQLite)
    fs::create_directories("data");
    SqliteDatabase db("data/medifind.db");
    SqliteUserRepository userRepo(db);
    SqliteProductRepository productRepo(db);
    SqliteBatchRepository batchRepo(db);
    SqliteOrderRepository orderRepo(db);
    SqliteOrderItemRepository itemRepo(db);
    SqlitePrescriptionRepository prescriptionRepo(db);
    SqliteAuditRepository auditRepo(db);
    log.info("main", "SQLite repositories initialized");

    // JWT Handler
    JWTHandler jwtHandler(config.jwtSecret, config.jwtIssuer, config.accessTokenTTL, config.refreshTokenTTL);

    // Services
    AuthService authService(userRepo, jwtHandler);
    UserService userService(userRepo);
    ProductService productService(productRepo);
    MedicineService medicineService(productRepo);
    BatchService batchService(batchRepo);
    InventoryService inventoryService(productRepo, batchRepo);
    ExpiryService expiryService(productRepo, batchRepo);
    OrderService orderService(orderRepo, itemRepo, batchRepo, productRepo, inventoryService);
    PrescriptionService rxService(prescriptionRepo, productRepo, inventoryService, &auditRepo);
    log.info("main", "Services initialized");

    // Seed default users with strong passwords
    if (!userRepo.emailExists("admin@medifind.demo")) {
        authService.registerUser("admin@medifind.demo", "Admin@123!", "System Administrator",
                                 "+1 000 000 0000", UserRole::Admin);
    }
    if (!userRepo.emailExists("employee@medifind.demo")) {
        authService.registerUser("employee@medifind.demo", "Emp@123!", "Pharmacy Employee",
                                 "+1 000 000 0001", UserRole::Employee);
    }
    if (!userRepo.emailExists("customer@medifind.demo")) {
        authService.registerUser("customer@medifind.demo", "Cust@123!", "Demo Customer",
                                 "+1 000 000 0002", UserRole::Customer);
    }
    log.info("main", "Default users seeded");

    // Seed sample products/batches (only if products table is empty)
    auto existing = productRepo.findAll();
    if (existing.empty()) {
        seedSampleData(productService, batchService);
    }
    log.info("main", "Sample data seeded");

    // Simple crow app without middleware for now
    MediFindApp app;

    // Health check
    CROW_ROUTE(app, "/api/health").methods(crow::HTTPMethod::Get)([]() {
        json body;
        body["status"] = "ok";
        body["service"] = "medifind-backend";
        body["version"] = "1.0.0";
        body["timestamp"] = currentTimeIso();
        return ok_response(body);
    });

    // Readiness check (for k8s)
    CROW_ROUTE(app, "/api/ready").methods(crow::HTTPMethod::Get)([]() {
        json body;
        body["status"] = "ready";
        return ok_response(body);
    });

    // Static file serving for frontend (SPA)
    // API routes take precedence, everything else serves static files or index.html for SPA routing
    auto serve_static = [](const crow::request& req, crow::response& res, const std::string& filepath) {
        std::string fullpath = "static/" + filepath;
        std::cout << "[static] Request: " << req.url << " -> " << fullpath << std::endl;
        
        // Debug: show current working directory
        std::cout << "[static] CWD: " << fs::current_path().string() << std::endl;
        std::cout << "[static] fullpath exists: " << (fs::exists(fullpath) ? "true" : "false") << std::endl;
        
        if (!fs::exists(fullpath)) {
            // For SPA routing: if not an API call and not a file, serve index.html
            if (filepath.find("api/") != 0 && filepath.find(".") == std::string::npos) {
                fullpath = "static/index.html";
                std::cout << "[static] Fallback to index.html: " << fullpath << " exists: " << (fs::exists(fullpath) ? "true" : "false") << std::endl;
            } else {
                res.code = 404;
                res.write("Not found");
                res.end();
                return;
            }
        }
        
        if (fs::is_directory(fullpath)) {
            fullpath += "/index.html";
        }
        
        // Determine content type
        std::string content_type = "text/plain";
        if (ends_with(fullpath, ".html")) content_type = "text/html";
        else if (ends_with(fullpath, ".js")) content_type = "application/javascript";
        else if (ends_with(fullpath, ".css")) content_type = "text/css";
        else if (ends_with(fullpath, ".png")) content_type = "image/png";
        else if (ends_with(fullpath, ".jpg") || ends_with(fullpath, ".jpeg")) content_type = "image/jpeg";
        else if (ends_with(fullpath, ".svg")) content_type = "image/svg+xml";
        else if (ends_with(fullpath, ".ico")) content_type = "image/x-icon";
        else if (ends_with(fullpath, ".json")) content_type = "application/json";
        else if (ends_with(fullpath, ".woff")) content_type = "font/woff";
        else if (ends_with(fullpath, ".woff2")) content_type = "font/woff2";
        else if (ends_with(fullpath, ".ttf")) content_type = "font/ttf";
        
        std::ifstream file(fullpath, std::ios::binary);
        if (!file) {
            std::cout << "[static] Failed to open file: " << fullpath << std::endl;
            res.code = 404;
            res.write("File not found");
            res.end();
            return;
        }
        
        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);
        
        std::string content(size, '\0');
        file.read(&content[0], size);
        std::cout << "[static] Serving " << fullpath << " (" << size << " bytes)" << std::endl;
        
        res.set_header("Content-Type", content_type);
        res.set_header("Cache-Control", ends_with(fullpath, ".html") ? "no-cache" : "public, max-age=31536000");
        res.write(content);
        res.end();
    };

    // Delegate to existing route setup (which includes rate limiting internally) - API routes FIRST
    setupAuthRoutes(app, authService, userService);

    // Product routes
    setupProductRoutes(app, productService, medicineService, batchService, inventoryService, expiryService, auditRepo);

    // Order routes
    setupOrderRoutes(app, orderService, productService, inventoryService, expiryService, rxService);

    // Prescription routes
    setupPrescriptionRoutes(app, rxService);

    // Catch-all route for static files and SPA routing (must be AFTER API routes)
    // This is a catch-all that will be tried last
    CROW_ROUTE(app, "/<path>")
    .methods(crow::HTTPMethod::Get)([&serve_static](const crow::request& req, crow::response& res, std::string path) {
        serve_static(req, res, path);
    });
    
    // Root route - serve index.html
    CROW_ROUTE(app, "/").methods(crow::HTTPMethod::Get)([&serve_static](const crow::request& req, crow::response& res) {
        serve_static(req, res, "index.html");
    });

    log.info("main", "MediFind backend starting", {
        {"address", "0.0.0.0"},
        {"port", config.port}
    });

    try {
        app.port(config.port).multithreaded().run();
    } catch (const std::exception& e) {
        log.fatal("main", "Crow run() exception", {{"error", e.what()}});
        return 1;
    } catch (...) {
        log.fatal("main", "Unknown exception in Crow run()");
        return 1;
    }

    return 0;
}
