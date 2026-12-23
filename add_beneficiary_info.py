#!/usr/bin/env python3
"""
Add beneficiary information to all createProduct calls in main.cpp
"""

import re

# Read the main.cpp file
with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Beneficiary information for each product
# Format: (product_name, [list of 14 additional arguments])
beneficiary_data = [
    # Antibiotics
    ("Amoxicillin 500mg", [
        'Bacterial infections (respiratory, urinary, skin, ear)',           # whereToUse
        'Take 500mg every 8 hours for 7-10 days with food.',               # howWhenToUse
        'Adults and children >3 months',                                   # safeAgeGroup
        'Infants <3 months',                                               # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Patients with bacterial infections requiring antibiotic therapy', # suitableFor
        'Penicillin allergy, mononucleosis, severe kidney disease',        # contraindications
        'B', 'Compatible', 'Dose adjustment in severe renal impairment',  # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution in liver disease',                               # hepaticImpairment
        'May reduce efficacy of oral contraceptives; interacts with allopurinol, methotrexate', # drugInteractions
        'Diarrhea, nausea, rash, allergic reactions',                      # sideEffects
        'Store at room temperature. Keep dry.'                             # storageInstructions
    ]),
    ("Azithromycin 500mg", [
        'Respiratory infections, skin infections, STDs',                   # whereToUse
        '500mg once daily for 3 days, 1 hour before or 2 hours after food.', # howWhenToUse
        'Adults and children >6 months',                                   # safeAgeGroup
        'Infants <6 months, severe liver disease',                         # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Patients with macrolide-susceptible infections',                  # suitableFor
        'Macrolide allergy, prolonged QT, severe liver impairment',        # contraindications
        'B', 'Compatible', 'No adjustment needed',                         # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                # hepaticImpairment
        'Antacids reduce absorption; warfarin, digoxin, statins interactions', # drugInteractions
        'GI upset, diarrhea, QT prolongation (rare)',                      # sideEffects
        'Store below 30°C. Protect from moisture.'                         # storageInstructions
    ]),
    ("Cefixime 200mg", [
        'UTI, respiratory infections, gonorrhea',                          # whereToUse
        '200mg twice daily or 400mg once daily for 7-14 days.',            # howWhenToUse
        'Adults and children >6 months',                                   # safeAgeGroup
        'Infants <6 months, severe renal impairment',                      # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Patients with susceptible bacterial infections',                  # suitableFor
        'Cephalosporin/penicillin allergy, severe renal impairment',       # contraindications
        'B', 'Compatible', 'Dose adjust if CrCl <20 mL/min',              # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                            # hepaticImpairment
        'May increase INR with warfarin; reduce typhoid vaccine efficacy', # drugInteractions
        'Diarrhea, nausea, headache, allergic reactions',                  # sideEffects
        'Store at room temperature. Keep dry.'                             # storageInstructions
    ]),
    ("Levofloxacin 500mg", [
        'Severe bacterial infections (respiratory, urinary, skin)',        # whereToUse
        '500mg once daily for 7-14 days. Take 2h before/after antacids.',  # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Children <18, pregnancy, epilepsy, QT prolongation',              # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Adults with severe bacterial infections',                         # suitableFor
        'Fluoroquinolone allergy, epilepsy, QT prolongation, tendon disorders', # contraindications
        'C', 'Contraindicated', 'Dose adjust in renal impairment',        # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                # hepaticImpairment
        'Increases QT with antiarrhythmics; NSAIDs increase seizure risk; antacids reduce absorption', # drugInteractions
        'Tendonitis, QT prolongation, CNS effects, photosensitivity',      # sideEffects
        'Store below 30°C'                                                 # storageInstructions
    ]),
    # Chronic Disease - Diabetes
    ("Metformin 500mg", [
        'Type 2 Diabetes mellitus, PCOS',                                  # whereToUse
        'Start 500mg twice daily with meals, titrate up to 2000mg/day.',   # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Children <10 years',                                              # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Type 2 diabetics, PCOS patients with insulin resistance',         # suitableFor
        'Severe renal impairment (eGFR<30), acute heart failure, lactic acidosis risk, pregnancy (use insulin)', # contraindications
        'B', 'Compatible', 'Contraindicated if eGFR<30; dose adjust 30-45', # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                            # hepaticImpairment
        'Cimetidine, contrast dye, alcohol increase lactic acidosis risk', # drugInteractions
        'GI upset (diarrhea, nausea), B12 deficiency long-term, lactic acidosis (rare)', # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    ("Glimepiride 2mg", [
        'Type 2 Diabetes when diet/exercise/metformin insufficient',       # whereToUse
        'Start 1-2mg once daily with breakfast, max 8mg/day.',             # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Children, type 1 diabetes, DKA',                                  # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Type 2 diabetics needing sulfonylurea',                           # suitableFor
        'Type 1 diabetes, DKA, severe hepatic/renal impairment, pregnancy', # contraindications
        'C', 'Contraindicated', 'Start low (0.5mg), monitor for hypoglycemia', # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                            # hepaticImpairment
        'NSAIDs, beta-blockers, alcohol increase hypoglycemia risk; miconazole increases effect', # drugInteractions
        'Hypoglycemia, weight gain, nausea, allergic reactions',           # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    ("Sitagliptin 100mg", [
        'Type 2 Diabetes as monotherapy or add-on therapy',                # whereToUse
        '100mg once daily, dose adjust to 50mg if eGFR 30-50, 25mg if <30.', # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Children <18',                                                    # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Type 2 diabetics needing DPP-4 inhibitor, renal impairment',      # suitableFor
        'Type 1 diabetes, DKA, hypersensitivity to sitagliptin',           # contraindications
        'B', 'Compatible', 'Dose adjust: 50mg if eGFR 30-50, 25mg if <30', # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                            # hepaticImpairment
        'No major interactions; digoxin levels may increase slightly',     # drugInteractions
        'Upper respiratory infection, headache, pancreatitis (rare)',      # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    # Chronic Disease - Hypertension
    ("Amlodipine 5mg", [
        'Hypertension, chronic stable angina',                             # whereToUse
        '5mg once daily, max 10mg/day. Can take with/without food.',       # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Severe aortic stenosis, cardiogenic shock, pregnancy',            # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Hypertensive patients, angina patients',                          # suitableFor
        'Severe aortic stenosis, cardiogenic shock, severe hypotension',   # contraindications
        'C', 'Contraindicated', 'No adjustment needed',                    # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                # hepaticImpairment
        'Simvastatin dose limit 20mg; grapefruit juice increases levels',  # drugInteractions
        'Peripheral edema, dizziness, flushing, palpitations',             # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    ("Telmisartan 40mg", [
        'Hypertension, cardiovascular risk reduction',                     # whereToUse
        '40mg once daily, max 80mg/day. With/without food.',               # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Pregnancy, bilateral renal artery stenosis, severe liver disease', # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Hypertensives, diabetics with proteinuria, CV risk reduction',    # suitableFor
        'Pregnancy, bilateral renal artery stenosis, severe hepatic impairment', # contraindications
        'D', 'Contraindicated', 'No adjustment needed',                    # pregnancyCategory, lactationSafety, renalImpairment
        'Contraindicated in severe hepatic impairment',                    # hepaticImpairment
        'Potassium supplements, K-sparing diuretics, lithium, NSAIDs',     # drugInteractions
        'Dizziness, hyperkalemia, hypotension, upper respiratory infection', # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    ("Metoprolol 50mg", [
        'Hypertension, angina, heart failure, post-MI',                    # whereToUse
        '50mg twice daily, max 200mg/day. With/after food.',               # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Severe bradycardia, heart block, cardiogenic shock, severe asthma', # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Hypertensives, angina, heart failure, post-MI patients',          # suitableFor
        'Severe bradycardia, heart block >1st degree, cardiogenic shock, decompensated HF, severe asthma', # contraindications
        'C', 'Compatible', 'No adjustment needed',                         # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                # hepaticImpairment
        'Verapamil/diltiazem (bradycardia); digoxin; insulin (mask hypoglycemia); CYP2D6 inhibitors', # drugInteractions
        'Fatigue, bradycardia, hypotension, depression, bronchospasm',     # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    # Chronic Disease - Thyroid
    ("Thyroxine 75mcg", [
        'Hypothyroidism, TSH suppression in thyroid cancer',               # whereToUse
        '75mcg once daily empty stomach 30-60 min before breakfast.',      # howWhenToUse
        'Adults and children (dose by weight/age)',                        # safeAgeGroup
        'Uncorrected adrenal insufficiency, thyrotoxicosis',               # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Hypothyroid patients, post-thyroidectomy',                        # suitableFor
        'Uncorrected adrenal insufficiency, acute MI, thyrotoxicosis',     # contraindications
        'A', 'Compatible', 'No adjustment; monitor TSH',                   # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment; monitor TSH',                                      # hepaticImpairment
        'Antacids, calcium, iron, PPIs reduce absorption; warfarin effect increased', # drugInteractions
        'Tachycardia, insomnia, weight loss, tremor, osteoporosis (overdose)', # sideEffects
        'Store at room temperature. Protect from light/moisture.'          # storageInstructions
    ]),
    ("Thyroxine 100mcg", [
        'Hypothyroidism, TSH suppression in thyroid cancer',               # whereToUse
        '100mcg once daily empty stomach 30-60 min before breakfast.',     # howWhenToUse
        'Adults and children (dose by weight/age)',                        # safeAgeGroup
        'Uncorrected adrenal insufficiency, thyrotoxicosis',               # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Hypothyroid patients requiring higher dose',                      # suitableFor
        'Uncorrected adrenal insufficiency, acute MI, thyrotoxicosis',     # contraindications
        'A', 'Compatible', 'No adjustment; monitor TSH',                   # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment; monitor TSH',                                      # hepaticImpairment
        'Antacids, calcium, iron, PPIs reduce absorption; warfarin effect increased', # drugInteractions
        'Tachycardia, insomnia, weight loss, tremor, osteoporosis (overdose)', # sideEffects
        'Store at room temperature. Protect from light/moisture.'          # storageInstructions
    ]),
    # Respiratory - Asthma/COPD
    ("Salbutamol Inhaler 100mcg", [
        'Acute bronchospasm in asthma/COPD, exercise-induced bronchospasm', # whereToUse
        '1-2 puffs (100-200mcg) as needed, max 8 puffs/day. Use spacer.',  # howWhenToUse
        'Adults and children >4 years',                                    # safeAgeGroup
        'Severe hypersensitivity to salbutamol',                           # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Asthma/COPD patients for rescue relief',                          # suitableFor
        'Hypersensitivity to salbutamol or excipients',                    # contraindications
        'C', 'Compatible', 'No adjustment needed',                         # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                            # hepaticImpairment
        'Beta-blockers (antagonize effect); diuretics (hypokalemia); MAOIs/TCAs', # drugInteractions
        'Tremor, tachycardia, headache, hypokalemia (high doses)',         # sideEffects
        'Store below 30°C. Do not puncture/incinerate canister.'           # storageInstructions
    ]),
    ("Formoterol+Budesonide 400/6mcg", [
        'Asthma maintenance, COPD maintenance',                            # whereToUse
        '1-2 inhalations twice daily (morning/evening). Rinse mouth after.', # howWhenToUse
        'Adults and adolescents >12 years',                                # safeAgeGroup
        'Children <12, acute bronchospasm (not a reliever)',               # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Asthma/COPD patients needing combination maintenance therapy',    # suitableFor
        'Hypersensitivity to formoterol/budesonide, acute bronchospasm',   # contraindications
        'C', 'Compatible', 'No adjustment needed',                         # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                            # hepaticImpairment
        'Beta-blockers, diuretics, MAOIs, TCAs, CYP3A4 inhibitors (ketoconazole)', # drugInteractions
        'Oral thrush, hoarseness, headache, tremor, pneumonia risk (COPD)', # sideEffects
        'Store below 30°C. Do not puncture/incinerate.'                    # storageInstructions
    ]),
    # Cardiac
    ("Atorvastatin 20mg", [
        'High cholesterol, cardiovascular risk reduction, familial hypercholesterolemia', # whereToUse
        '20mg once daily at bedtime. Max 80mg/day.',                       # howWhenToUse
        'Adults 18+, children >10 (heterozygous FH)',                      # safeAgeGroup
        'Active liver disease, pregnancy, breastfeeding',                  # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Patients with hypercholesterolemia, high CV risk',                # suitableFor
        'Active liver disease, pregnancy, breastfeeding, hypersensitivity', # contraindications
        'X', 'Contraindicated', 'No adjustment needed',                    # pregnancyCategory, lactationSafety, renalImpairment
        'Contraindicated in active liver disease',                         # hepaticImpairment
        'CYP3A4 inhibitors (clarithromycin, itraconazole); grapefruit; warfarin; fenofibrate', # drugInteractions
        'Myalgia, elevated LFTs, diabetes risk, rhabdomyolysis (rare)',    # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
    ("Clopidogrel 75mg", [
        'ACS, post-MI, stroke, PAD, post-PCI stent',                       # whereToUse
        '75mg once daily. Loading dose 300-600mg if acute.',               # howWhenToUse
        'Adults 18+',                                                      # safeAgeGroup
        'Active pathological bleeding, severe liver disease',              # restrictedAgeGroup
        'rx',                                                              # restrictionLevel
        'Post-stent, post-MI, stroke, PAD patients',                       # suitableFor
        'Active bleeding, severe hepatic impairment, hypersensitivity',    # contraindications
        'B', 'Contraindicated', 'No adjustment needed',                    # pregnancyCategory, lactationSafety, renalImpairment
        'Contraindicated in severe hepatic impairment',                    # hepaticImpairment
        'PPIs (omeprazole reduce effect); NSAIDs, anticoagulants (bleeding)', # drugInteractions
        'Bleeding, bruising, diarrhea, TTP (rare)',                        # sideEffects
        'Store at room temperature'                                        # storageInstructions
    ]),
]

# Function to add beneficiary info to a createProduct call
def add_beneficiary_args(match, product_name, extra_args):
    """Replace a createProduct call with one that includes beneficiary args"""
    # The match is the full call
    call = match.group(0)
    # Find the closing parenthesis before the semicolon
    # We need to insert the extra args before the final )
    # The call ends with );
    if call.rstrip().endswith(');'):
        # Remove ); and add extra args
        new_call = call.rstrip()[:-2]  # remove );
        if not new_call.rstrip().endswith('('):
            new_call += ', '
        new_call += ', '.join(extra_args)
        new_call += ');'
        return new_call
    return call

# Process each product
for product_name, extra_args in beneficiary_data:
    # Escape special regex chars in product name
    escaped_name = re.escape(product_name)
    # Pattern to match the createProduct call for this product
    pattern = rf'(int p\d+\s*=\s*productService\.createProduct\([^;]*{escaped_name}[^;]*\);)'
    
    def repl(m):
        return add_beneficiary_args(m, product_name, extra_args)
    
    content = re.sub(pattern, repl, content, flags=re.DOTALL)

# Write the modified content back
with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print("Updated main.cpp with beneficiary information for", len(beneficiary_data), "products")