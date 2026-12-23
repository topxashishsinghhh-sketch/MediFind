#!/usr/bin/env python3
"""
Add beneficiary information to ALL createProduct calls in main.cpp
"""

import re

# Read the main.cpp file
with open(r'C:\Users\AV\MediFind\backend\src\main.cpp', 'r', encoding='utf-8') as f:
    content = f.read()

# Complete beneficiary data for all 48 products
beneficiary_data = [
    # p1-p16 already done, continuing from p17
    ("Pantoprazole 40mg", [
        'GERD, erosive esophagitis, H. pylori eradication, Zollinger-Ellison', # whereToUse
        '40mg once daily before breakfast. 14-day course for H. pylori.',       # howWhenToUse
        'Adults 18+',                                                           # safeAgeGroup
        'Hypersensitivity to PPIs',                                             # restrictedAgeGroup
        'rx',                                                                   # restrictionLevel
        'GERD, ulcer, H. pylori patients',                                      # suitableFor
        'Hypersensitivity to pantoprazole or substituted benzimidazoles',       # contraindications
        'B', 'Compatible', 'No adjustment needed',                              # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                                 # hepaticImpairment
        'Reduces absorption of ketoconazole, atazanavir; increases methotrexate', # drugInteractions
        'Headache, diarrhea, nausea, abdominal pain, B12 deficiency (long-term)', # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Paracetamol 500mg", [
        'Pain, fever, headache, body aches',                                    # whereToUse
        '500mg every 4-6 hours, max 4g/day. With/without food.',               # howWhenToUse
        'Adults and children >2 years (dose by weight)',                       # safeAgeGroup
        'Severe liver disease, alcohol dependence',                             # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'General population for pain/fever',                                    # suitableFor
        'Severe liver disease, alcohol dependence, G6PD deficiency',            # contraindications
        'B', 'Compatible', 'No adjustment',                                     # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                     # hepaticImpairment
        'Warfarin (increases INR), alcohol increases hepatotoxicity',           # drugInteractions
        'Rare: hepatotoxicity at high doses, rash',                             # sideEffects
        'Store below 30°C'                                                      # storageInstructions
    ]),
    ("Paracetamol 650mg", [
        'Severe pain, high fever, post-operative pain',                         # whereToUse
        '650mg every 6-8 hours, max 3.9g/day. With food.',                     # howWhenToUse
        'Adults and children >12 years',                                        # safeAgeGroup
        'Children <12 years, severe liver disease',                             # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults with severe pain/fever',                                        # suitableFor
        'Severe liver disease, alcohol dependence, children <12',               # contraindications
        'B', 'Compatible', 'No adjustment',                                     # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                     # hepaticImpairment
        'Warfarin (increases INR), alcohol increases hepatotoxicity',           # drugInteractions
        'Rare: hepatotoxicity at high doses, rash',                             # sideEffects
        'Store below 30°C'                                                      # storageInstructions
    ]),
    ("Ibuprofen 400mg", [
        'Pain, inflammation, fever, dysmenorrhea',                              # whereToUse
        '400mg every 6-8 hours with food, max 1.2g/day OTC.',                  # howWhenToUse
        'Adults and children >6 months (dose by weight)',                      # safeAgeGroup
        'Active GI bleed, severe heart failure, severe renal/hepatic impairment, pregnancy 3rd trimester', # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults with pain/inflammation/fever',                                  # suitableFor
        'Active GI bleed, severe HF, severe renal/hepatic impairment, 3rd trimester pregnancy', # contraindications
        'B', 'Contraindicated', 'Use lowest dose shortest duration',            # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                     # hepaticImpairment
        'Warfarin (bleeding risk), ACEi (renal), lithium, methotrexate, other NSAIDs', # drugInteractions
        'GI upset, ulcer, renal impairment, cardiovascular events',             # sideEffects
        'Store below 30°C'                                                      # storageInstructions
    ]),
    ("Diclofenac 50mg", [
        'Osteoarthritis, rheumatoid arthritis, ankylosing spondylitis, acute gout', # whereToUse
        '50mg 2-3 times daily with food, max 150mg/day.',                       # howWhenToUse
        'Adults 18+',                                                           # safeAgeGroup
        'GI bleed, severe HF, renal/hepatic impairment, pregnancy, children',   # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Arthritis patients, acute gout',                                       # suitableFor
        'Active GI bleed, severe HF, renal/hepatic impairment, pregnancy, children <14', # contraindications
        'C', 'Contraindicated', 'Use lowest dose shortest duration',            # pregnancyCategory, lactationSafety, renalImpairment
        'Contraindicated in severe hepatic impairment',                         # hepaticImpairment
        'Warfarin (bleeding risk), ACEi (renal), lithium, methotrexate, other NSAIDs', # drugInteractions
        'GI upset, ulcer, renal impairment, cardiovascular events',             # sideEffects
        'Store below 30°C'                                                      # storageInstructions
    ]),
    ("Cetirizine 10mg", [
        'Allergic rhinitis, urticaria, allergic conjunctivitis',                # whereToUse
        '10mg once daily. Can take with/without food.',                         # howWhenToUse
        'Adults and children >2 years',                                         # safeAgeGroup
        'Severe renal impairment (CrCl<10), children <2 years',                # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Allergy patients (seasonal/perennial), chronic urticaria',             # suitableFor
        'Severe renal impairment (CrCl<10), hypersensitivity to cetirizine/hydroxyzine', # contraindications
        'B', 'Compatible', 'Dose adjust: 5mg if CrCl<10',                       # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                                 # hepaticImpairment
        'Theophylline (reduces clearance); alcohol (additive sedation)',        # drugInteractions
        'Somnolence (10%), dry mouth, headache, fatigue',                       # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Levocetirizine 5mg", [
        'Allergic rhinitis, chronic urticaria',                                 # whereToUse
        '5mg once daily in evening. With/without food.',                        # howWhenToUse
        'Adults and children >6 years',                                         # safeAgeGroup
        'Severe renal impairment (CrCl<10), children <6 years',                # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Allergy patients needing potent antihistamine',                        # suitableFor
        'Severe renal impairment (CrCl<10), hypersensitivity to levocetirizine/cetirizine', # contraindications
        'B', 'Compatible', 'Dose adjust: 2.5mg if CrCl<10',                     # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                                 # hepaticImpairment
        'Ritonavir, theophylline; alcohol (additive sedation)',                 # drugInteractions
        'Somnolence, dry mouth, headache, fatigue, nasopharyngitis',            # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Fexofenadine 120mg", [
        'Seasonal allergic rhinitis, chronic idiopathic urticaria',             # whereToUse
        '120mg once daily with water. Do not take with fruit juice.',           # howWhenToUse
        'Adults and children >12 years',                                        # safeAgeGroup
        'Severe renal impairment, children <12 years',                          # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Allergy patients needing non-sedating antihistamine',                  # suitableFor
        'Severe renal impairment, hypersensitivity to fexofenadine',            # contraindications
        'C', 'Contraindicated', 'Dose adjust in severe renal impairment',       # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                                 # hepaticImpairment
        'Antacids (reduce absorption); ketoconazole, erythromycin (increase levels)', # drugInteractions
        'Headache, nausea, dizziness, dysmenorrhea',                            # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Ranitidine 150mg", [
        'Heartburn, acid indigestion, GERD, ulcer prevention',                  # whereToUse
        '150mg twice daily or 300mg at bedtime. With/without food.',            # howWhenToUse
        'Adults 18+',                                                           # safeAgeGroup
        'Severe renal impairment (CrCl<50), porphyria',                         # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults with occasional heartburn/acidity',                             # suitableFor
        'Severe renal impairment, porphyria, hypersensitivity to ranitidine',   # contraindications
        'B', 'Compatible', 'Dose reduce to 150mg/day if CrCl<50',              # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                     # hepaticImpairment
        'Reduces absorption of ketoconazole, atazanavir; may affect CYP450',    # drugInteractions
        'Headache, diarrhea, constipation, dizziness',                          # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Omeprazole 20mg", [
        'Frequent heartburn (2+ days/week), GERD',                              # whereToUse
        '20mg once daily before breakfast for 14 days. Not for immediate relief.', # howWhenToUse
        'Adults 18+',                                                           # safeAgeGroup
        'Hypersensitivity to PPIs, children <18',                               # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults with frequent heartburn',                                       # suitableFor
        'Hypersensitivity to omeprazole/benzimidazoles, concurrent rilpivirine', # contraindications
        'C', 'Compatible', 'No adjustment needed',                              # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                                 # hepaticImpairment
        'Clopidogrel (reduced activation); ketoconazole, atazanavir (reduced absorption); warfarin', # drugInteractions
        'Headache, abdominal pain, nausea, diarrhea, B12 deficiency (long-term)', # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Cough Syrup 100ml (Dry)", [
        'Dry, irritating cough, throat irritation',                             # whereToUse
        '10ml (2 tsp) 3-4 times daily. Shake well before use.',                 # howWhenToUse
        'Adults and children >6 years',                                         # safeAgeGroup
        'Children <6 years, productive cough, chronic cough',                   # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults/children with dry cough',                                       # suitableFor
        'Children <6, productive cough, chronic cough >2 weeks, hypersensitivity', # contraindications
        'C', 'Compatible', 'No adjustment needed',                              # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                                 # hepaticImpairment
        'Alcohol (additive sedation); MAOIs',                                   # drugInteractions
        'Drowsiness, nausea, dizziness',                                        # sideEffects
        'Store below 30°C. Use within 1 month of opening.'                      # storageInstructions
    ]),
    ("Cough Syrup 100ml (Wet)", [
        'Chesty cough with phlegm, productive cough',                           # whereToUse
        '10ml (2 tsp) 3-4 times daily. Drink plenty of fluids.',                # howWhenToUse
        'Adults and children >6 years',                                         # safeAgeGroup
        'Children <6 years, dry cough, chronic cough',                          # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults/children with productive cough',                                # suitableFor
        'Children <6, dry cough, chronic cough >2 weeks, hypersensitivity',     # contraindications
        'C', 'Compatible', 'No adjustment needed',                              # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                                 # hepaticImpairment
        'Alcohol (additive sedation); MAOIs',                                   # drugInteractions
        'Nausea, vomiting, stomach upset, dizziness',                           # sideEffects
        'Store below 30°C. Use within 1 month of opening.'                      # storageInstructions
    ]),
    ("Vitamin D3 60000 IU", [
        'Vitamin D deficiency, osteoporosis, rickets prevention',               # whereToUse
        '60,000 IU once weekly for 8 weeks, then monthly. With milk/food.',     # howWhenToUse
        'Adults and children >12 years (dose adjusted)',                        # safeAgeGroup
        'Hypercalcemia, hypervitaminosis D, sarcoidosis, kidney stones',        # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Vitamin D deficient patients, osteoporosis, elderly',                  # suitableFor
        'Hypercalcemia, hypervitaminosis D, sarcoidosis, severe renal impairment', # contraindications
        'C', 'Compatible', 'Use with caution; monitor calcium',                 # pregnancyCategory, lactationSafety, renalImpairment
        'Use with caution',                                                     # hepaticImpairment
        'Thiazides (hypercalcemia); digoxin (toxicity); anticonvulsants (increase metabolism)', # drugInteractions
        'Rare: hypercalcemia (nausea, vomiting, weakness), kidney stones',      # sideEffects
        'Store at room temperature. Protect from light.'                        # storageInstructions
    ]),
    ("Calcium 500mg + D3 250 IU", [
        'Osteoporosis, osteopenia, calcium/vitamin D deficiency',               # whereToUse
        '1 tablet twice daily after meals.',                                    # howWhenToUse
        'Adults 50+, postmenopausal women, elderly',                            # safeAgeGroup
        'Hypercalcemia, kidney stones, severe renal impairment',                # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Postmenopausal women, elderly, osteoporosis patients',                 # suitableFor
        'Hypercalcemia, hypercalciuria, severe renal impairment, sarcoidosis',  # contraindications
        'B', 'Compatible', 'Contraindicated in severe renal impairment',        # pregnancyCategory, lactationSafety, renalImpairment
        'Safe',                                                                 # hepaticImpairment
        'Thiazides (hypercalcemia); tetracyclines, quinolones (reduced absorption); bisphosphonates', # drugInteractions
        'Constipation, bloating, gas, kidney stones (long-term high dose)',     # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Multivitamin + Minerals", [
        'Nutritional supplementation, deficiency prevention',                   # whereToUse
        '1 tablet daily with meal.',                                            # howWhenToUse
        'Adults 18+',                                                           # safeAgeGroup
        'Hypersensitivity to any component, iron overload disorders',           # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Adults with inadequate dietary intake, elderly',                       # suitableFor
        'Iron overload (hemochromatosis, thalassemia), hypersensitivity',       # contraindications
        'A', 'Compatible', 'No adjustment needed',                              # pregnancyCategory, lactationSafety, renalImpairment
        'No adjustment needed',                                                 # hepaticImpairment
        'Antacids, tetracyclines, quinolones (separate by 2h); warfarin (vit K)', # drugInteractions
        'GI upset, nausea (take with food), dark stools (iron)',                # sideEffects
        'Store at room temperature'                                             # storageInstructions
    ]),
    ("Digital BP Monitor (Upper Arm)", [
        'Home blood pressure monitoring, hypertension management',              # whereToUse
        'Sit quietly 5 min, place cuff on bare upper arm, press start.',        # howWhenToUse
        'Adults 18+ (cuff size 22-42cm)',                                       # safeAgeGroup
        'Children (use pediatric cuff), severe arrhythmias',                    # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Hypertensives, elderly, pregnant women, home monitoring',              # suitableFor
        'Severe arrhythmias (may give inaccurate readings), children without pediatric cuff', # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'None (device)',                                                        # drugInteractions
        'None (non-invasive)',                                                  # sideEffects
        'Store at room temperature. Avoid extreme temps/humidity. Check calibration yearly.' # storageInstructions
    ]),
    ("Digital BP Monitor (Wrist)", [
        'Home blood pressure monitoring, travel',                               # whereToUse
        'Sit with elbow on table, wrist at heart level, press start.',          # howWhenToUse
        'Adults 18+ (wrist circumference 13.5-21.5cm)',                         # safeAgeGroup
        'Children, severe arrhythmias, peripheral vascular disease',            # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Travelers, elderly with arm mobility issues',                          # suitableFor
        'Severe arrhythmias, peripheral vascular disease, children',            # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'None (device)',                                                        # drugInteractions
        'None (non-invasive)',                                                  # sideEffects
        'Store at room temperature. Avoid extreme temps. Keep wrist at heart level during use.' # storageInstructions
    ]),
    ("Glucometer Kit with 50 Strips", [
        'Blood glucose monitoring for diabetes management',                     # whereToUse
        'Wash hands, insert strip, prick finger, apply blood, read result.',    # howWhenToUse
        'Diabetics of all ages (adult supervision for children)',               # safeAgeGroup
        'Neonates (use neonatal strips), severe dehydration, shock',            # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Type 1/2 diabetics, gestational diabetes, pre-diabetics',              # suitableFor
        'Neonates without appropriate strips, severe dehydration, shock',       # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'None (device)',                                                        # drugInteractions
        'Minor pain/bruising at puncture site',                                 # sideEffects
        'Store at 10-40°C. Keep strips in sealed vial. Check expiry.'           # storageInstructions
    ]),
    ("Pulse Oximeter Fingertip", [
        'SpO2 and pulse rate monitoring at home/clinic',                        # whereToUse
        'Insert finger, wait for reading. Keep hand still and warm.',           # howWhenToUse
        'Adults and children >2 years (pediatric probe for infants)',           # safeAgeGroup
        'Severe anemia, carbon monoxide poisoning, nail polish/artificial nails', # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'COPD, asthma, heart failure, sleep apnea, COVID monitoring',           # suitableFor
        'Severe anemia, CO poisoning, methemoglobinemia, poor perfusion',       # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'None (device)',                                                        # drugInteractions
        'None (non-invasive)',                                                  # sideEffects
        'Store at room temperature. Clean sensor with alcohol wipe. Replace batteries.' # storageInstructions
    ]),
    ("Digital Thermometer Infrared", [
        'Non-contact temperature screening for all ages',                       # whereToUse
        'Hold 3-5cm from forehead, press button, read in 1 second.',            # howWhenToUse
        'All ages (ideal for infants/children)',                                # safeAgeGroup
        'Sweaty forehead, drafts, direct sunlight (false readings)',            # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Families with children, clinics, workplaces',                          # suitableFor
        'Not for medical diagnosis of hypothermia/hyperthermia',                # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'None (device)',                                                        # drugInteractions
        'Sweat, hair, drafts, sunlight affect accuracy',                        # sideEffects
        'Store at room temperature. Clean lens with soft cloth.'                # storageInstructions
    ]),
    ("First Aid Kit Complete", [
        'Home, car, workplace, travel first aid',                               # whereToUse
        'Follow included guide for each item. Replace used items promptly.',    # howWhenToUse
        'All ages (adult supervision for children)',                            # safeAgeGroup
        'Allergies to specific components (latex, adhesives)',                  # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Every household, car, workplace',                                      # suitableFor
        'Allergies to specific components (latex, adhesives, antiseptics)',     # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'Check expiry dates regularly; replace used items',                     # drugInteractions
        'Minor cuts/scrapes from scissors/tweezers',                            # sideEffects
        'Store in cool dry place. Check every 6 months.'                        # storageInstructions
    ]),
    ("Adhesive Bandages 100pcs", [
        'Minor cuts, scrapes, blisters',                                        # whereToUse
        'Clean wound, dry skin, apply bandage. Change daily or when wet.',      # howWhenToUse
        'All ages (adult supervision for children)',                            # safeAgeGroup
        'Allergy to adhesives, latex',                                          # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Everyone for minor wound care',                                        # suitableFor
        'Adhesive/latex allergy',                                               # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'Remove gently to avoid skin trauma',                                   # drugInteractions
        'Mild skin irritation from adhesive',                                   # sideEffects
        'Store in cool dry place.'                                              # storageInstructions
    ]),
    ("Antiseptic Liquid 500ml", [
        'Wound cleansing, surface disinfection, personal hygiene',              # whereToUse
        'Wound: 1 capful in 100ml water. Surface: 2 capfuls in 1L water.',      # howWhenToUse
        'All ages (dilute for children)',                                       # safeAgeGroup
        'Eczema, broken skin (undiluted), allergy to chloroxylenol',            # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'General wound care, household disinfection',                           # suitableFor
        'Eczema, broken skin (undiluted), chloroxylenol allergy',               # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'Inactivated by organic matter; do not mix with soaps/detergents',      # drugInteractions
        'Skin irritation if undiluted, allergic contact dermatitis',            # sideEffects
        'Store below 30°C. Keep away from children.'                            # storageInstructions
    ]),
    ("Antiseptic Cream 30g", [
        'Minor cuts, burns, abrasions, insect bites',                           # whereToUse
        'Clean area, apply thin layer 2-3 times daily. Cover if needed.',       # howWhenToUse
        'All ages (supervision for young children)',                            # safeAgeGroup
        'Allergy to chlorhexidine/centrimide, deep wounds',                     # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'Minor wound care for all ages',                                        # suitableFor
        'Allergy to chlorhexidine/centrimide, deep/puncture wounds',            # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'Do not use with soap/other antiseptics',                               # drugInteractions
        'Contact dermatitis, stinging on application',                          # sideEffects
        'Store below 30°C. Do not freeze.'                                      # storageInstructions
    ]),
    ("Hand Sanitizer 500ml (70% Alcohol)", [
        'Hand hygiene when soap/water unavailable',                             # whereToUse
        'Apply coin-sized amount, rub 20 sec until dry. No water needed.',      # howWhenToUse
        'Adults and children >2 years (supervision)',                           # safeAgeGroup
        'Broken skin, eczema, alcohol allergy',                                 # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'General public for hand hygiene',                                      # suitableFor
        'Broken skin, eczema, alcohol allergy',                                 # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'Flammable - keep away from fire/heat',                                 # drugInteractions
        'Dryness, irritation with frequent use',                                # sideEffects
        'Store in cool place. Keep away from fire.'                             # storageInstructions
    ]),
    ("Surgical Masks 50pcs (3-ply)", [
        'Respiratory protection, infection control, pollution',                 # whereToUse
        'Cover nose/mouth, pinch nose clip, secure ear loops. Change every 4-8 hours.', # howWhenToUse
        'Adults and children >2 years (pediatric size)',                        # safeAgeGroup
        'Severe respiratory distress, children <2 unsupervised',                # restrictedAgeGroup
        'otc',                                                                  # restrictionLevel
        'General public, healthcare settings, travel',                          # suitableFor
        'Severe respiratory distress, children <2 unsupervised',                # contraindications
        '', '', '', '',                                                         # pregnancyCategory, lactationSafety, renalImpairment, hepaticImpairment
        'Single use only; do not reuse or wash',                                # drugInteractions
        'Ear discomfort, skin irritation from prolonged wear',                  # sideEffects
        'Store in dry place. Check expiry.'                                     # storageInstructions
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
updated = [0]  # Use list to allow modification in nested function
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

print(f"Updated main.cpp with beneficiary information for {updated} products")