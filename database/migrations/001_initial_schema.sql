-- SQLite schema for the local course-project application.
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY,
    username TEXT NOT NULL COLLATE NOCASE UNIQUE,
    password_hash TEXT NOT NULL,
    password_salt TEXT NOT NULL,
    role TEXT NOT NULL CHECK (role IN ('FARMER', 'EXPERT', 'ADMIN')),
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1)),
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS crops (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL UNIQUE,
    description TEXT NOT NULL DEFAULT '',
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1))
);

CREATE TABLE IF NOT EXISTS symptoms (
    id INTEGER PRIMARY KEY,
    crop_id INTEGER NOT NULL REFERENCES crops(id),
    name TEXT NOT NULL,
    description TEXT NOT NULL DEFAULT '',
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1)),
    UNIQUE (crop_id, name),
    UNIQUE (id, crop_id)
);

CREATE TABLE IF NOT EXISTS problems (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL UNIQUE,
    explanation TEXT NOT NULL,
    is_fictional INTEGER NOT NULL DEFAULT 1 CHECK (is_fictional IN (0, 1)),
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1))
);

CREATE TABLE IF NOT EXISTS advice (
    id INTEGER PRIMARY KEY,
    problem_id INTEGER NOT NULL REFERENCES problems(id),
    treatment TEXT NOT NULL,
    prevention TEXT NOT NULL,
    source_note TEXT NOT NULL,
    is_fictional INTEGER NOT NULL DEFAULT 1 CHECK (is_fictional IN (0, 1)),
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1))
);

CREATE TABLE IF NOT EXISTS diagnostic_rules (
    id INTEGER PRIMARY KEY,
    crop_id INTEGER NOT NULL REFERENCES crops(id),
    problem_id INTEGER NOT NULL REFERENCES problems(id),
    active INTEGER NOT NULL DEFAULT 1 CHECK (active IN (0, 1)),
    UNIQUE (id, crop_id)
);

CREATE TABLE IF NOT EXISTS rule_symptoms (
    rule_id INTEGER NOT NULL,
    crop_id INTEGER NOT NULL,
    symptom_id INTEGER NOT NULL,
    PRIMARY KEY (rule_id, symptom_id),
    FOREIGN KEY (rule_id, crop_id) REFERENCES diagnostic_rules(id, crop_id) ON DELETE CASCADE,
    FOREIGN KEY (symptom_id, crop_id) REFERENCES symptoms(id, crop_id)
);

CREATE TABLE IF NOT EXISTS analyses (
    id INTEGER PRIMARY KEY,
    farmer_id INTEGER NOT NULL REFERENCES users(id),
    crop_id INTEGER NOT NULL REFERENCES crops(id),
    selected_symptoms_json TEXT NOT NULL CHECK (json_valid(selected_symptoms_json)),
    created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE IF NOT EXISTS analysis_results (
    id INTEGER PRIMARY KEY,
    analysis_id INTEGER NOT NULL REFERENCES analyses(id) ON DELETE CASCADE,
    rank INTEGER NOT NULL CHECK (rank > 0),
    rule_id INTEGER NOT NULL REFERENCES diagnostic_rules(id),
    problem_id INTEGER NOT NULL REFERENCES problems(id),
    matched_symptoms_json TEXT NOT NULL CHECK (json_valid(matched_symptoms_json)),
    missing_symptoms_json TEXT NOT NULL CHECK (json_valid(missing_symptoms_json)),
    matched_count INTEGER NOT NULL CHECK (matched_count > 0),
    required_count INTEGER NOT NULL CHECK (required_count > 0),
    score_percent INTEGER NOT NULL CHECK (score_percent BETWEEN 0 AND 100),
    problem_snapshot TEXT NOT NULL,
    advice_snapshot_json TEXT NOT NULL CHECK (json_valid(advice_snapshot_json)),
    UNIQUE (analysis_id, rank)
);

CREATE TABLE IF NOT EXISTS sessions (
    id INTEGER PRIMARY KEY,
    user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
    token_hash TEXT NOT NULL UNIQUE,
    expires_at INTEGER NOT NULL,
    created_at INTEGER NOT NULL DEFAULT (unixepoch())
);

CREATE INDEX IF NOT EXISTS idx_symptoms_crop_active ON symptoms(crop_id, active);
CREATE INDEX IF NOT EXISTS idx_rules_crop_active ON diagnostic_rules(crop_id, active);
CREATE INDEX IF NOT EXISTS idx_rule_symptoms_symptom ON rule_symptoms(symptom_id, crop_id);
CREATE INDEX IF NOT EXISTS idx_advice_problem_active ON advice(problem_id, active);
CREATE INDEX IF NOT EXISTS idx_analyses_farmer_date ON analyses(farmer_id, created_at DESC);
CREATE INDEX IF NOT EXISTS idx_sessions_token_expiry ON sessions(token_hash, expires_at);
