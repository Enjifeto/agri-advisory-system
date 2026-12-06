-- FICTIONAL DEMO DATA ONLY. These rules are software examples, not agricultural advice.
INSERT OR IGNORE INTO crops (id, name, description) VALUES
    (1, 'Demo maize crop', 'Fictional crop entry used only to exercise the application.'),
    (2, 'Demo tomato crop', 'Fictional crop entry used only to exercise the application.');

INSERT OR IGNORE INTO symptoms (id, crop_id, name, description) VALUES
    (10, 1, 'Demo leaf spots', 'Fictional symptom label for software demonstration.'),
    (11, 1, 'Demo yellowing', 'Fictional symptom label for software demonstration.'),
    (12, 1, 'Demo leaf curling', 'Fictional symptom label for software demonstration.'),
    (20, 2, 'Demo stem discoloration', 'Fictional symptom label for software demonstration.');

INSERT OR IGNORE INTO problems (id, name, explanation, is_fictional) VALUES
    (501, 'Fictional sample problem A', 'Fictional record for software demonstration only; not a crop diagnosis.', 1),
    (502, 'Fictional sample problem B', 'Fictional record for software demonstration only; not a crop diagnosis.', 1);

INSERT OR IGNORE INTO advice (id, problem_id, treatment, prevention, source_note, is_fictional) VALUES
    (1501, 501,
     'Demo only: ask a qualified local agricultural expert to confirm before treating.',
     'Demo only: consult locally approved integrated pest management guidance.',
     'FICTIONAL SOFTWARE DEMO. Contains no pesticide or dosage recommendation.', 1),
    (1502, 502,
     'Demo only: ask a qualified local agricultural expert to confirm before treating.',
     'Demo only: consult locally approved integrated pest management guidance.',
     'FICTIONAL SOFTWARE DEMO. Contains no pesticide or dosage recommendation.', 1);

INSERT OR IGNORE INTO diagnostic_rules (id, crop_id, problem_id) VALUES
    (101, 1, 501),
    (102, 1, 502);

INSERT OR IGNORE INTO rule_symptoms (rule_id, crop_id, symptom_id) VALUES
    (101, 1, 10), (101, 1, 11), (101, 1, 12),
    (102, 1, 10), (102, 1, 12);
