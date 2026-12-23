#!/usr/bin/env python3
"""
Add beneficiary information to ALL createProduct calls in main.cpp - single comprehensive script
"""

import re

# Read the main.cpp file
with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Complete beneficiary data for ALL 48 products
# Each entry: (product_name, [list of 14 additional arguments as C++ string literals])
beneficiary_data = [
    # p1-p4: Antibiotics
    ("Amoxicillin 500mg", [
        '"Bacterial infections (respiratory, urinary, skin, ear)"',
        '"Take 500mg every 8 hours for 7-10 days with food."',
        '"Adults and children >3 months"',
        '"Infants <3 months"',
        '"rx"',
        '"Patients with bacterial infections requiring antibiotic therapy"',
        '"Penicillin allergy, mononucleosis, severe kidney disease"',
        '"B"', '"Compatible"', '"Dose adjustment in severe renal impairment"',
        '"Use with caution in liver disease"',
        '"May reduce efficacy of oral contraceptives; interacts with allopurinol, methotrexate"',
        '"Diarrhea, nausea, rash, allergic reactions"',
        '"Store at room temperature. Keep dry."'
    ]),
    ("Azithromycin 500mg", [
        '"Respiratory infections, skin infections, STDs"',
        '"500mg once daily for 3 days, 1 hour before or 2 hours after food."',
        '"Adults and children >6 months"',
        '"Infants <6 months, severe liver disease"',
        '"rx"',
        '"Patients with macrolide-susceptible infections"',
        '"Macrolide allergy, prolonged QT, severe liver impairment"',
        '"B"', '"Compatible"', '"No adjustment needed"',
        '"Use with caution"',
        '"Antacids reduce absorption; warfarin, digoxin, statins interactions"',
        '"GI upset, diarrhea, QT prolongation (rare)"',
        '"Store below 30C. Protect from moisture."'
    ]),
    ("Cefixime 200mg", [
        '"UTI, respiratory infections, gonorrhea"',
        '"200mg twice daily or 400mg once daily for 7-14 days."',
        '"Adults and children >6 months"',
        '"Infants <6 months, severe renal impairment"',
        '"rx"',
        '"Patients with susceptible bacterial infections"',
        '"Cephalosporin/penicillin allergy, severe renal impairment"',
        '"B"', '"Compatible"', '"Dose adjust if CrCl <20 mL/min"',
        '"Safe"',
        '"May increase INR with warfarin; reduce typhoid vaccine efficacy"',
        '"Diarrhea, nausea, headache, allergic reactions"',
        '"Store at room temperature. Keep dry."'
    ]),
    ("Levofloxacin 500mg", [
        '"Severe bacterial infections (respiratory, urinary, skin)"',
        '"500mg once daily for 7-14 days. Take 2h before/after antacids."',
        '"Adults 18+"',
        '"Children <18, pregnancy, epilepsy, QT prolongation"',
        '"rx"',
        '"Adults with severe bacterial infections"',
        '"Fluoroquinolone allergy, epilepsy, QT prolongation, tendon disorders"',
        '"C"', '"Contraindicated"', '"Dose adjust in renal impairment"',
        '"Use with caution"',
        '"Increases QT with antiarrhythmics; NSAIDs increase seizure risk; antacids reduce absorption"',
        '"Tendonitis, QT prolongation, CNS effects, photosensitivity"',
        '"Store below 30C"'
    ]),
    # p5-p7: Chronic Disease - Diabetes
    ("Metformin 500mg", [
        '"Type 2 Diabetes mellitus, PCOS"',
        '"Start 500mg twice daily with meals, titrate up to 2000mg/day."',
        '"Adults 18+"',
        '"Children <10 years"',
        '"rx"',
        '"Type 2 diabetics, PCOS patients with insulin resistance"',
        '"Severe renal impairment (eGFR<30), acute heart failure, lactic acidosis risk, pregnancy (use insulin)"',
        '"B"', '"Compatible"', '"Contraindicated if eGFR<30; dose adjust 30-45"',
        '"Safe"',
        '"Cimetidine, contrast dye, alcohol increase lactic acidosis risk"',
        '"GI upset (diarrhea, nausea), B12 deficiency long-term, lactic acidosis (rare)"',
        '"Store at room temperature"'
    ]),
    ("Glimepiride 2mg", [
        '"Type 2 Diabetes when diet/exercise/metformin insufficient"',
        '"Start 1-2mg once daily with breakfast, max 8mg/day."',
        '"Adults 18+"',
        '"Children, type 1 diabetes, DKA"',
        '"rx"',
        '"Type 2 diabetics needing sulfonylurea"',
        '"Type 1 diabetes, DKA, severe hepatic/renal impairment, pregnancy"',
        '"C"', '"Contraindicated"', '"Start low (0.5mg), monitor for hypoglycemia"',
        '"Safe"',
        '"NSAIDs, beta-blockers, alcohol increase hypoglycemia risk; miconazole increases effect"',
        '"Hypoglycemia, weight gain, nausea, allergic reactions"',
        '"Store at room temperature"'
    ]),
    ("Sitagliptin 100mg", [
        '"Type 2 Diabetes as monotherapy or add-on therapy"',
        '"100mg once daily, dose adjust to 50mg if eGFR 30-50, 25mg if <30."',
        '"Adults 18+"',
        '"Children <18"',
        '"rx"',
        '"Type 2 diabetics needing DPP-4 inhibitor, renal impairment"',
        '"Type 1 diabetes, DKA, hypersensitivity to sitagliptin"',
        '"B"', '"Compatible"', '"Dose adjust: 50mg if eGFR 30-50, 25mg if <30"',
        '"Safe"',
        '"No major interactions; digoxin levels may increase slightly"',
        '"Upper respiratory infection, headache, pancreatitis (rare)"',
        '"Store at room temperature"'
    ]),
    # p8-p10: Chronic Disease - Hypertension
    ("Amlodipine 5mg", [
        '"Hypertension, chronic stable angina"',
        '"5mg once daily, max 10mg/day. Can take with/without food."',
        '"Adults 18+"',
        '"Severe aortic stenosis, cardiogenic shock, pregnancy"',
        '"rx"',
        '"Hypertensive patients, angina patients"',
        '"Severe aortic stenosis, cardiogenic shock, severe hypotension"',
        '"C"', '"Contraindicated"', '"No adjustment needed"',
        '"Use with caution"',
        '"Simvastatin dose limit 20mg; grapefruit juice increases levels"',
        '"Peripheral edema, dizziness, flushing, palpitations"',
        '"Store at room temperature"'
    ]),
    ("Telmisartan 40mg", [
        '"Hypertension, cardiovascular risk reduction"',
        '"40mg once daily, max 80mg/day. With/without food."',
        '"Adults 18+"',
        '"Pregnancy, bilateral renal artery stenosis, severe liver disease"',
        '"rx"',
        '"Hypertensives, diabetics with proteinuria, CV risk reduction"',
        '"Pregnancy, bilateral renal artery stenosis, severe hepatic impairment"',
        '"D"', '"Contraindicated"', '"No adjustment needed"',
        '"Contraindicated in severe hepatic impairment"',
        '"Potassium supplements, K-sparing diuretics, lithium, NSAIDs"',
        '"Dizziness, hyperkalemia, hypotension, upper respiratory infection"',
        '"Store at room temperature"'
    ]),
    ("Metoprolol 50mg", [
        '"Hypertension, angina, heart failure, post-MI"',
        '"50mg twice daily, max 200mg/day. With/after food."',
        '"Adults 18+"',
        '"Severe bradycardia, heart block, cardiogenic shock, severe asthma"',
        '"rx"',
        '"Hypertensives, angina, heart failure, post-MI patients"',
        '"Severe bradycardia, heart block >1st degree, cardiogenic shock, decompensated HF, severe asthma"',
        '"C"', '"Compatible"', '"No adjustment needed"',
        '"Use with caution"',
        '"Verapamil/diltiazem (bradycardia); digoxin; insulin (mask hypoglycemia); CYP2D6 inhibitors"',
        '"Fatigue, bradycardia, hypotension, depression, bronchospasm"',
        '"Store at room temperature"'
    ]),
    # p11-p12: Chronic Disease - Thyroid
    ("Thyroxine 75mcg", [
        '"Hypothyroidism, TSH suppression in thyroid cancer"',
        '"75mcg once daily empty stomach 30-60 min before breakfast."',
        '"Adults and children (dose by weight/age)"',
        '"Uncorrected adrenal insufficiency, thyrotoxicosis"',
        '"rx"',
        '"Hypothyroid patients, post-thyroidectomy"',
        '"Uncorrected adrenal insufficiency, acute MI, thyrotoxicosis"',
        '"A"', '"Compatible"', '"No adjustment; monitor TSH"',
        '"No adjustment; monitor TSH"',
        '"Antacids, calcium, iron, PPIs reduce absorption; warfarin effect increased"',
        '"Tachycardia, insomnia, weight loss, tremor, osteoporosis (overdose)"',
        '"Store at room temperature. Protect from light/moisture."'
    ]),
    ("Thyroxine 100mcg", [
        '"Hypothyroidism, TSH suppression in thyroid cancer"',
        '"100mcg once daily empty stomach 30-60 min before breakfast."',
        '"Adults and children (dose by weight/age)"',
        '"Uncorrected adrenal insufficiency, thyrotoxicosis"',
        '"rx"',
        '"Hypothyroid patients requiring higher dose"',
        '"Uncorrected adrenal insufficiency, acute MI, thyrotoxicosis"',
        '"A"', '"Compatible"', '"No adjustment; monitor TSH"',
        '"No adjustment; monitor TSH"',
        '"Antacids, calcium, iron, PPIs reduce absorption; warfarin effect increased"',
        '"Tachycardia, insomnia, weight loss, tremor, osteoporosis (overdose)"',
        '"Store at room temperature. Protect from light/moisture."'
    ]),
    # p13-p14: Respiratory - Asthma/COPD
    ("Salbutamol Inhaler 100mcg", [
        '"Acute bronchospasm in asthma/COPD, exercise-induced bronchospasm"',
        '"1-2 puffs (100-200mcg) as needed, max 8 puffs/day. Use spacer."',
        '"Adults and children >4 years"',
        '"Severe hypersensitivity to salbutamol"',
        '"rx"',
        '"Asthma/COPD patients for rescue relief"',
        '"Hypersensitivity to salbutamol or excipients"',
        '"C"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Beta-blockers (antagonize effect); diuretics (hypokalemia); MAOIs/TCAs"',
        '"Tremor, tachycardia, headache, hypokalemia (high doses)"',
        '"Store below 30C. Do not puncture/incinerate canister."'
    ]),
    ("Formoterol+Budesonide 400/6mcg", [
        '"Asthma maintenance, COPD maintenance"',
        '"1-2 inhalations twice daily (morning/evening). Rinse mouth after."',
        '"Adults and adolescents >12 years"',
        '"Children <12, acute bronchospasm (not a reliever)"',
        '"rx"',
        '"Asthma/COPD patients needing combination maintenance therapy"',
        '"Hypersensitivity to formoterol/budesonide, acute bronchospasm"',
        '"C"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Beta-blockers, diuretics, MAOIs, TCAs, CYP3A4 inhibitors (ketoconazole)"',
        '"Oral thrush, hoarseness, headache, tremor, pneumonia risk (COPD)"',
        '"Store below 30C. Do not puncture/incinerate."'
    ]),
    # p15-p16: Cardiac
    ("Atorvastatin 20mg", [
        '"High cholesterol, cardiovascular risk reduction, familial hypercholesterolemia"',
        '"20mg once daily at bedtime. Max 80mg/day."',
        '"Adults 18+, children >10 (heterozygous FH)"',
        '"Active liver disease, pregnancy, breastfeeding"',
        '"rx"',
        '"Patients with hypercholesterolemia, high CV risk"',
        '"Active liver disease, pregnancy, breastfeeding, hypersensitivity"',
        '"X"', '"Contraindicated"', '"No adjustment needed"',
        '"Contraindicated in active liver disease"',
        '"CYP3A4 inhibitors (clarithromycin, itraconazole); grapefruit; warfarin; fenofibrate"',
        '"Myalgia, elevated LFTs, diabetes risk, rhabdomyolysis (rare)"',
        '"Store at room temperature"'
    ]),
    ("Clopidogrel 75mg", [
        '"ACS, post-MI, stroke, PAD, post-PCI stent"',
        '"75mg once daily. Loading dose 300-600mg if acute."',
        '"Adults 18+"',
        '"Active pathological bleeding, severe liver disease"',
        '"rx"',
        '"Post-stent, post-MI, stroke, PAD patients"',
        '"Active bleeding, severe hepatic impairment, hypersensitivity"',
        '"B"', '"Contraindicated"', '"No adjustment needed"',
        '"Contraindicated in severe hepatic impairment"',
        '"PPIs (omeprazole reduce effect); NSAIDs, anticoagulants (bleeding)"',
        '"Bleeding, bruising, diarrhea, TTP (rare)"',
        '"Store at room temperature"'
    ]),
    # p17: Gastric
    ("Pantoprazole 40mg", [
        '"GERD, erosive esophagitis, H. pylori eradication, Zollinger-Ellison"',
        '"40mg once daily before breakfast. 14-day course for H. pylori."',
        '"Adults 18+"',
        '"Hypersensitivity to PPIs"',
        '"rx"',
        '"GERD, ulcer, H. pylori patients"',
        '"Hypersensitivity to pantoprazole or substituted benzimidazoles"',
        '"B"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Reduces absorption of ketoconazole, atazanavir; increases methotrexate"',
        '"Headache, diarrhea, nausea, abdominal pain, B12 deficiency (long-term)"',
        '"Store at room temperature"'
    ]),
    # p18-p21: OTC Pain/Fever
    ("Paracetamol 500mg", [
        '"Pain, fever, headache, body aches"',
        '"500mg every 4-6 hours, max 4g/day. With/without food."',
        '"Adults and children >2 years (dose by weight)"',
        '"Severe liver disease, alcohol dependence"',
        '"otc"',
        '"General population for pain/fever"',
        '"Severe liver disease, alcohol dependence, G6PD deficiency"',
        '"B"', '"Compatible"', '"No adjustment"',
        '"Use with caution"',
        '"Warfarin (increases INR), alcohol increases hepatotoxicity"',
        '"Rare: hepatotoxicity at high doses, rash"',
        '"Store below 30C"'
    ]),
    ("Paracetamol 650mg", [
        '"Severe pain, high fever, post-operative pain"',
        '"650mg every 6-8 hours, max 3.9g/day. With food."',
        '"Adults and children >12 years"',
        '"Children <12 years, severe liver disease"',
        '"otc"',
        '"Adults with severe pain/fever"',
        '"Severe liver disease, alcohol dependence, children <12"',
        '"B"', '"Compatible"', '"No adjustment"',
        '"Use with caution"',
        '"Warfarin (increases INR), alcohol increases hepatotoxicity"',
        '"Rare: hepatotoxicity at high doses, rash"',
        '"Store below 30C"'
    ]),
    ("Ibuprofen 400mg", [
        '"Pain, inflammation, fever, dysmenorrhea"',
        '"400mg every 6-8 hours with food, max 1.2g/day OTC."',
        '"Adults and children >6 months (dose by weight)"',
        '"Active GI bleed, severe heart failure, severe renal/hepatic impairment, pregnancy 3rd trimester"',
        '"otc"',
        '"Adults with pain/inflammation/fever"',
        '"Active GI bleed, severe HF, severe renal/hepatic impairment, 3rd trimester pregnancy"',
        '"B"', '"Contraindicated"', '"Use lowest dose shortest duration"',
        '"Use with caution"',
        '"Warfarin (bleeding risk), ACEi (renal), lithium, methotrexate, other NSAIDs"',
        '"GI upset, ulcer, renal impairment, cardiovascular events"',
        '"Store below 30C"'
    ]),
    ("Diclofenac 50mg", [
        '"Osteoarthritis, rheumatoid arthritis, ankylosing spondylitis, acute gout"',
        '"50mg 2-3 times daily with food, max 150mg/day."',
        '"Adults 18+"',
        '"GI bleed, severe HF, renal/hepatic impairment, pregnancy, children"',
        '"otc"',
        '"Arthritis patients, acute gout"',
        '"Active GI bleed, severe HF, renal/hepatic impairment, pregnancy, children <14"',
        '"C"', '"Contraindicated"', '"Use lowest dose shortest duration"',
        '"Contraindicated in severe hepatic impairment"',
        '"Warfarin (bleeding risk), ACEi (renal), lithium, methotrexate, other NSAIDs"',
        '"GI upset, ulcer, renal impairment, cardiovascular events"',
        '"Store below 30C"'
    ]),
    # p22-p24: OTC Allergy
    ("Cetirizine 10mg", [
        '"Allergic rhinitis, urticaria, allergic conjunctivitis"',
        '"10mg once daily. Can take with/without food."',
        '"Adults and children >2 years"',
        '"Severe renal impairment (CrCl<10), children <2 years"',
        '"otc"',
        '"Allergy patients (seasonal/perennial), chronic urticaria"',
        '"Severe renal impairment (CrCl<10), hypersensitivity to cetirizine/hydroxyzine"',
        '"B"', '"Compatible"', '"Dose adjust: 5mg if CrCl<10"',
        '"Safe"',
        '"Theophylline (reduces clearance); alcohol (additive sedation)"',
        '"Somnolence (10%), dry mouth, headache, fatigue"',
        '"Store at room temperature"'
    ]),
    ("Levocetirizine 5mg", [
        '"Allergic rhinitis, chronic urticaria"',
        '"5mg once daily in evening. With/without food."',
        '"Adults and children >6 years"',
        '"Severe renal impairment (CrCl<10), children <6 years"',
        '"otc"',
        '"Allergy patients needing potent antihistamine"',
        '"Severe renal impairment (CrCl<10), hypersensitivity to levocetirizine/cetirizine"',
        '"B"', '"Compatible"', '"Dose adjust: 2.5mg if CrCl<10"',
        '"Safe"',
        '"Ritonavir, theophylline; alcohol (additive sedation)"',
        '"Somnolence, dry mouth, headache, fatigue, nasopharyngitis"',
        '"Store at room temperature"'
    ]),
    ("Fexofenadine 120mg", [
        '"Seasonal allergic rhinitis, chronic idiopathic urticaria"',
        '"120mg once daily with water. Do not take with fruit juice."',
        '"Adults and children >12 years"',
        '"Severe renal impairment, children <12 years"',
        '"otc"',
        '"Allergy patients needing non-sedating antihistamine"',
        '"Severe renal impairment, hypersensitivity to fexofenadine"',
        '"C"', '"Contraindicated"', '"Dose adjust in severe renal impairment"',
        '"Safe"',
        '"Antacids (reduce absorption); ketoconazole, erythromycin (increase levels)"',
        '"Headache, nausea, dizziness, dysmenorrhea"',
        '"Store at room temperature"'
    ]),
    # p25-p26: OTC Gastric
    ("Ranitidine 150mg", [
        '"Heartburn, acid indigestion, GERD, ulcer prevention"',
        '"150mg twice daily or 300mg at bedtime. With/without food."',
        '"Adults 18+"',
        '"Severe renal impairment (CrCl<50), porphyria"',
        '"otc"',
        '"Adults with occasional heartburn/acidity"',
        '"Severe renal impairment, porphyria, hypersensitivity to ranitidine"',
        '"B"', '"Compatible"', '"Dose reduce to 150mg/day if CrCl<50"',
        '"Use with caution"',
        '"Reduces absorption of ketoconazole, atazanavir; may affect CYP450"',
        '"Headache, diarrhea, constipation, dizziness"',
        '"Store at room temperature"'
    ]),
    ("Omeprazole 20mg", [
        '"Frequent heartburn (2+ days/week), GERD"',
        '"20mg once daily before breakfast for 14 days. Not for immediate relief."',
        '"Adults 18+"',
        '"Hypersensitivity to PPIs, children <18"',
        '"otc"',
        '"Adults with frequent heartburn"',
        '"Hypersensitivity to omeprazole/benzimidazoles, concurrent rilpivirine"',
        '"C"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Clopidogrel (reduced activation); ketoconazole, atazanavir (reduced absorption); warfarin"',
        '"Headache, abdominal pain, nausea, diarrhea, B12 deficiency (long-term)"',
        '"Store at room temperature"'
    ]),
    # p27-p28: OTC Cold/Cough
    ("Cough Syrup 100ml (Dry)", [
        '"Dry, irritating cough, throat irritation"',
        '"10ml (2 tsp) 3-4 times daily. Shake well before use."',
        '"Adults and children >6 years"',
        '"Children <6 years, productive cough, chronic cough"',
        '"otc"',
        '"Adults/children with dry cough"',
        '"Children <6, productive cough, chronic cough >2 weeks, hypersensitivity"',
        '"C"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Alcohol (additive sedation); MAOIs"',
        '"Drowsiness, nausea, dizziness"',
        '"Store below 30C. Use within 1 month of opening."'
    ]),
    ("Cough Syrup 100ml (Wet)", [
        '"Chesty cough with phlegm, productive cough"',
        '"10ml (2 tsp) 3-4 times daily. Drink plenty of fluids."',
        '"Adults and children >6 years"',
        '"Children <6 years, dry cough, chronic cough"',
        '"otc"',
        '"Adults/children with productive cough"',
        '"Children <6, dry cough, chronic cough >2 weeks, hypersensitivity"',
        '"C"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Alcohol (additive sedation); MAOIs"',
        '"Nausea, vomiting, stomach upset, dizziness"',
        '"Store below 30C. Use within 1 month of opening."'
    ]),
    # p29-p31: OTC Vitamins/Supplements
    ("Vitamin D3 60000 IU", [
        '"Vitamin D deficiency, osteoporosis, rickets prevention"',
        '"60,000 IU once weekly for 8 weeks, then monthly. With milk/food."',
        '"Adults and children >12 years (dose adjusted)"',
        '"Hypercalcemia, hypervitaminosis D, sarcoidosis, kidney stones"',
        '"otc"',
        '"Vitamin D deficient patients, osteoporosis, elderly"',
        '"Hypercalcemia, hypervitaminosis D, sarcoidosis, severe renal impairment"',
        '"C"', '"Compatible"', '"Use with caution; monitor calcium"',
        '"Use with caution"',
        '"Thiazides (hypercalcemia); digoxin (toxicity); anticonvulsants (increase metabolism)"',
        '"Rare: hypercalcemia (nausea, vomiting, weakness), kidney stones"',
        '"Store at room temperature. Protect from light."'
    ]),
    ("Calcium 500mg + D3 250 IU", [
        '"Osteoporosis, osteopenia, calcium/vitamin D deficiency"',
        '"1 tablet twice daily after meals."',
        '"Adults 50+, postmenopausal women, elderly"',
        '"Hypercalcemia, kidney stones, severe renal impairment"',
        '"otc"',
        '"Postmenopausal women, elderly, osteoporosis patients"',
        '"Hypercalcemia, hypercalciuria, severe renal impairment, sarcoidosis"',
        '"B"', '"Compatible"', '"Contraindicated in severe renal impairment"',
        '"Safe"',
        '"Thiazides (hypercalcemia); tetracyclines, quinolones (reduced absorption); bisphosphonates"',
        '"Constipation, bloating, gas, kidney stones (long-term high dose)"',
        '"Store at room temperature"'
    ]),
    ("Multivitamin + Minerals", [
        '"Nutritional supplementation, deficiency prevention"',
        '"1 tablet daily with meal."',
        '"Adults 18+"',
        '"Hypersensitivity to any component, iron overload disorders"',
        '"otc"',
        '"Adults with inadequate dietary intake, elderly"',
        '"Iron overload (hemochromatosis, thalassemia), hypersensitivity"',
        '"A"', '"Compatible"', '"No adjustment needed"',
        '"No adjustment needed"',
        '"Antacids, tetracyclines, quinolones (separate by 2h); warfarin (vit K)"',
        '"GI upset, nausea (take with food), dark stools (iron)"',
        '"Store at room temperature"'
    ]),
    # p32-p36: Healthcare - Monitoring Devices
    ("Digital BP Monitor (Upper Arm)", [
        '"Home blood pressure monitoring, hypertension management"',
        '"Sit quietly 5 min, place cuff on bare upper arm, press start."',
        '"Adults 18+ (cuff size 22-42cm)"',
        '"Children (use pediatric cuff), severe arrhythmias"',
        '"otc"',
        '"Hypertensives, elderly, pregnant women, home monitoring"',
        '"Severe arrhythmias (may give inaccurate readings), children without pediatric cuff"',
        '""', '""', '""', '""',
        '"None (device)"',
        '"None (non-invasive)"',
        '"Store at room temperature. Avoid extreme temps/humidity. Check calibration yearly."'
    ]),
    ("Digital BP Monitor (Wrist)", [
        '"Home blood pressure monitoring, travel"',
        '"Sit with elbow on table, wrist at heart level, press start."',
        '"Adults 18+ (wrist circumference 13.5-21.5cm)"',
        '"Children, severe arrhythmias, peripheral vascular disease"',
        '"otc"',
        '"Travelers, elderly with arm mobility issues"',
        '"Severe arrhythmias, peripheral vascular disease, children"',
        '""', '""', '""', '""',
        '"None (device)"',
        '"None (non-invasive)"',
        '"Store at room temperature. Avoid extreme temps. Keep wrist at heart level during use."'
    ]),
    ("Glucometer Kit with 50 Strips", [
        '"Blood glucose monitoring for diabetes management"',
        '"Wash hands, insert strip, prick finger, apply blood, read result."',
        '"Diabetics of all ages (adult supervision for children)"',
        '"Neonates (use neonatal strips), severe dehydration, shock"',
        '"otc"',
        '"Type 1/2 diabetics, gestational diabetes, pre-diabetics"',
        '"Neonates without appropriate strips, severe dehydration, shock"',
        '""', '""', '""', '""',
        '"None (device)"',
        '"Minor pain/bruising at puncture site"',
        '"Store at 10-40C. Keep strips in sealed vial. Check expiry."'
    ]),
    ("Pulse Oximeter Fingertip", [
        '"SpO2 and pulse rate monitoring at home/clinic"',
        '"Insert finger, wait for reading. Keep hand still and warm."',
        '"Adults and children >2 years (pediatric probe for infants)"',
        '"Severe anemia, carbon monoxide poisoning, nail polish/artificial nails"',
        '"otc"',
        '"COPD, asthma, heart failure, sleep apnea, COVID monitoring"',
        '"Severe anemia, CO poisoning, methemoglobinemia, poor perfusion"',
        '""', '""', '""', '""',
        '"None (device)"',
        '"None (non-invasive)"',
        '"Store at room temperature. Clean sensor with alcohol wipe. Replace batteries."'
    ]),
    ("Digital Thermometer Infrared", [
        '"Non-contact temperature screening for all ages"',
        '"Hold 3-5cm from forehead, press button, read in 1 second."',
        '"All ages (ideal for infants/children)"',
        '"Sweaty forehead, drafts, direct sunlight (false readings)"',
        '"otc"',
        '"Families with children, clinics, workplaces"',
        '"Not for medical diagnosis of hypothermia/hyperthermia"',
        '""', '""', '""', '""',
        '"None (device)"',
        '"Sweat, hair, drafts, sunlight affect accuracy"',
        '"Store at room temperature. Clean lens with soft cloth."'
    ]),
    # p37-p42: Healthcare - First Aid & Protection
    ("First Aid Kit Complete", [
        '"Home, car, workplace, travel first aid"',
        '"Follow included guide for each item. Replace used items promptly."',
        '"All ages (adult supervision for children)"',
        '"Allergies to specific components (latex, adhesives)"',
        '"otc"',
        '"Every household, car, workplace"',
        '"Allergies to specific components (latex, adhesives, antiseptics)"',
        '""', '""', '""', '""',
        '"Check expiry dates regularly; replace used items"',
        '"Minor cuts/scrapes from scissors/tweezers"',
        '"Store in cool dry place. Check every 6 months."'
    ]),
    ("Adhesive Bandages 100pcs", [
        '"Minor cuts, scrapes, blisters"',
        '"Clean wound, dry skin, apply bandage. Change daily or when wet."',
        '"All ages (adult supervision for children)"',
        '"Allergy to adhesives, latex"',
        '"otc"',
        '"Everyone for minor wound care"',
        '"Adhesive/latex allergy"',
        '""', '""', '""', '""',
        '"Remove gently to avoid skin trauma"',
        '"Mild skin irritation from adhesive"',
        '"Store in cool dry place."'
    ]),
    ("Antiseptic Liquid 500ml", [
        '"Wound cleansing, surface disinfection, personal hygiene"',
        '"Wound: 1 capful in 100ml water. Surface: 2 capfuls in 1L water."',
        '"All ages (dilute for children)"',
        '"Eczema, broken skin (undiluted), allergy to chloroxylenol"',
        '"otc"',
        '"General wound care, household disinfection"',
        '"Eczema, broken skin (undiluted), chloroxylenol allergy"',
        '""', '""', '""', '""',
        '"Inactivated by organic matter; do not mix with soaps/detergents"',
        '"Skin irritation if undiluted, allergic contact dermatitis"',
        '"Store below 30C. Keep away from children."'
    ]),
    ("Antiseptic Cream 30g", [
        '"Minor cuts, burns, abrasions, insect bites"',
        '"Clean area, apply thin layer 2-3 times daily. Cover if needed."',
        '"All ages (supervision for young children)"',
        '"Allergy to chlorhexidine/centrimide, deep wounds"',
        '"otc"',
        '"Minor wound care for all ages"',
        '"Allergy to chlorhexidine/centrimide, deep/puncture wounds"',
        '""', '""', '""', '""',
        '"Do not use with soap/other antiseptics"',
        '"Contact dermatitis, stinging on application"',
        '"Store below 30C. Do not freeze."'
    ]),
    ("Hand Sanitizer 500ml (70% Alcohol)", [
        '"Hand hygiene when soap/water unavailable"',
        '"Apply coin-sized amount, rub 20 sec until dry. No water needed."',
        '"Adults and children >2 years (supervision)"',
        '"Broken skin, eczema, alcohol allergy"',
        '"otc"',
        '"General public for hand hygiene"',
        '"Broken skin, eczema, alcohol allergy"',
        '""', '""', '""', '""',
        '"Flammable - keep away from fire/heat"',
        '"Dryness, irritation with frequent use"',
        '"Store in cool place. Keep away from fire."'
    ]),
    ("Surgical Masks 50pcs (3-ply)", [
        '"Respiratory protection, infection control, pollution"',
        '"Cover nose/mouth, pinch nose clip, secure ear loops. Change every 4-8 hours."',
        '"Adults and children >2 years (pediatric size)"',
        '"Severe respiratory distress, children <2 unsupervised"',
        '"otc"',
        '"General public, healthcare settings, travel"',
        '"Severe respiratory distress, children <2 unsupervised"',
        '""', '""', '""', '""',
        '"Single use only; do not reuse or wash"',
        '"Ear discomfort, skin irritation from prolonged wear"',
        '"Store in dry place. Check expiry."'
    ]),
]

# Function to add beneficiary args to a createProduct call
def add_beneficiary_args(match, product_name, extra_args):
    call = match.group(0)
    # Find the last ) before ;
    if call.rstrip().endswith(');'):
        new_call = call.rstrip()[:-2]  # remove );
        if not new_call.rstrip().endswith('('):
            new_call += ', '
        new_call += ', '.join(extra_args)
        new_call += ');'
        return new_call
    return call

# Process each product
updated = [0]
for product_name, extra_args in beneficiary_data:
    escaped_name = re.escape(product_name)
    pattern = rf'(int p\d+\s*=\s*productService\.createProduct\([^;]*{escaped_name}[^;]*\);)'
    
    def repl(m, pn=product_name, ea=extra_args):
        updated[0] += 1
        return add_beneficiary_args(m, pn, ea)
    
    new_content = re.sub(pattern, repl, content, flags=re.DOTALL)
    if new_content != content:
        content = new_content
    else:
        print(f"WARNING: Could not find pattern for: {product_name}")

# Write the modified content back
with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'w', encoding='utf-8') as f:
    f.write(content)

print(f"Updated main.cpp with beneficiary information for {updated[0]} products")