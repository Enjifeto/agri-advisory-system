"use strict";

const API_BASE = window.AGRI_API_BASE || "http://localhost:8080/api";
const TOKEN_KEY = "agri-session-token";
const state = { registering: false, crops: [], historyOpen: false };

const byId = (id) => document.getElementById(id);
const authPanel = byId("auth-panel");
const analysisPanel = byId("analysis-panel");
const resultsPanel = byId("results-panel");
const historyPanel = byId("history-panel");
const notice = byId("notice");

function setNotice(message, kind = "info") {
  notice.textContent = message;
  notice.dataset.kind = kind;
  notice.hidden = !message;
}

function setBusy(button, busy, text) {
  if (!button.dataset.idleText) button.dataset.idleText = button.textContent;
  button.disabled = busy;
  button.textContent = busy ? text : button.dataset.idleText;
}

async function request(path, options = {}) {
  const headers = new Headers(options.headers || {});
  if (options.body) headers.set("Content-Type", "application/json");
  const token = sessionStorage.getItem(TOKEN_KEY);
  if (token) headers.set("Authorization", `Bearer ${token}`);
  let response;
  try {
    response = await fetch(`${API_BASE}${path}`, { ...options, headers });
  } catch {
    throw new Error("The advisory service is unavailable. Start the local API and try again.");
  }
  const raw = await response.text();
  let payload = {};
  if (raw) {
    try { payload = JSON.parse(raw); }
    catch { throw new Error("The service returned an invalid response."); }
  }
  if (!response.ok) throw new Error(payload.error || "The request could not be completed.");
  return payload;
}

function showFarmerApp() {
  authPanel.hidden = true;
  analysisPanel.hidden = false;
  byId("history-button").hidden = false;
  byId("sign-out-button").hidden = false;
  loadCrops();
}

function showSignedOut() {
  sessionStorage.removeItem(TOKEN_KEY);
  authPanel.hidden = false;
  analysisPanel.hidden = true;
  historyPanel.hidden = true;
  resultsPanel.hidden = true;
  byId("history-button").hidden = true;
  byId("sign-out-button").hidden = true;
}

function makeList(items, emptyLabel) {
  const list = document.createElement("ul");
  if (!items || items.length === 0) {
    const item = document.createElement("li");
    item.textContent = emptyLabel;
    list.append(item);
    return list;
  }
  for (const entry of items) {
    const item = document.createElement("li");
    item.textContent = typeof entry === "string" ? entry : entry.name;
    list.append(item);
  }
  return list;
}

function renderResults(results) {
  const container = byId("results-list");
  container.replaceChildren();
  resultsPanel.hidden = false;
  if (!results || results.length === 0) {
    const empty = document.createElement("div");
    empty.className = "empty-state";
    empty.textContent = "No available rule matched these symptoms. Please consult a qualified local agricultural expert.";
    container.append(empty);
    resultsPanel.scrollIntoView({ behavior: "smooth", block: "start" });
    return;
  }

  for (const result of results) {
    const card = document.createElement("article");
    card.className = "result-card";
    const title = document.createElement("h3");
    title.textContent = result.problem.name;
    const score = document.createElement("p");
    score.className = "result-meta";
    score.textContent = `Match level: ${result.score.matched}/${result.score.required} (${result.score.percent}%)`;
    card.append(title, score);

    const evidence = document.createElement("div");
    evidence.className = "evidence-grid";
    const matched = document.createElement("section");
    const matchedTitle = document.createElement("h4");
    matchedTitle.textContent = "Matched symptoms";
    matched.append(matchedTitle, makeList(result.matched_symptoms, "No symptom details returned."));
    const missing = document.createElement("section");
    const missingTitle = document.createElement("h4");
    missingTitle.textContent = "Required symptoms not selected";
    missing.append(missingTitle, makeList(result.missing_symptoms, "None"));
    evidence.append(matched, missing);
    card.append(evidence);

    if (result.problem.explanation) {
      const explanation = document.createElement("p");
      explanation.textContent = result.problem.explanation;
      card.append(explanation);
    }
    for (const advice of result.advice || []) {
      const block = document.createElement("section");
      block.className = "advice-block";
      const treatmentTitle = document.createElement("strong");
      treatmentTitle.textContent = "Treatment guidance";
      const treatment = document.createElement("p");
      treatment.textContent = advice.treatment;
      const preventionTitle = document.createElement("strong");
      preventionTitle.textContent = "Prevention guidance";
      const prevention = document.createElement("p");
      prevention.textContent = advice.prevention;
      block.append(treatmentTitle, treatment, preventionTitle, prevention);
      if (advice.fictional_sample) {
        const fictional = document.createElement("p");
        fictional.textContent = "Fictional software sample; not agricultural advice.";
        block.append(fictional);
      }
      card.append(block);
    }
    container.append(card);
  }
  resultsPanel.scrollIntoView({ behavior: "smooth", block: "start" });
}

async function loadCrops() {
  const select = byId("crop-select");
  select.replaceChildren(new Option("Loading crops…", ""));
  try {
    const data = await request("/crops");
    state.crops = Array.isArray(data.crops) ? data.crops : data;
    select.replaceChildren(new Option("Choose a crop", ""));
    for (const crop of state.crops) select.add(new Option(crop.name, String(crop.id)));
    if (state.crops.length === 0) setNotice("No crops are available yet. Ask an expert to add the knowledge base.", "empty");
  } catch (error) {
    select.replaceChildren(new Option("Could not load crops", ""));
    setNotice(error.message, "error");
  }
}

async function loadSymptoms(cropId) {
  const fieldset = byId("symptoms-fieldset");
  const list = byId("symptoms-list");
  list.replaceChildren();
  fieldset.disabled = true;
  if (!cropId) return;
  byId("symptoms-help").textContent = "Loading symptoms…";
  try {
    const data = await request(`/crops/${encodeURIComponent(cropId)}/symptoms`);
    const symptoms = Array.isArray(data.symptoms) ? data.symptoms : data;
    if (symptoms.length === 0) {
      byId("symptoms-help").textContent = "No symptoms are listed for this crop yet.";
      return;
    }
    for (const symptom of symptoms) {
      const label = document.createElement("label");
      label.className = "symptom-option";
      const input = document.createElement("input");
      input.type = "checkbox";
      input.name = "symptom_ids";
      input.value = String(symptom.id);
      const text = document.createElement("span");
      text.textContent = symptom.name;
      label.append(input, text);
      list.append(label);
    }
    byId("symptoms-help").textContent = "Choose one or more symptoms that you can observe.";
    fieldset.disabled = false;
  } catch (error) {
    byId("symptoms-help").textContent = error.message;
  }
}

byId("auth-mode-button").addEventListener("click", () => {
  state.registering = !state.registering;
  byId("auth-title").textContent = state.registering ? "Create a farmer account" : "Sign in";
  byId("auth-submit").textContent = state.registering ? "Create account" : "Sign in";
  byId("auth-mode-button").textContent = state.registering ? "Back to sign in" : "Create an account";
  byId("password").autocomplete = state.registering ? "new-password" : "current-password";
  byId("auth-help").textContent = state.registering
    ? "Use a unique username and a strong password. New accounts are farmers."
    : "Use your farmer account to run an analysis and view your history.";
});

byId("auth-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const button = byId("auth-submit");
  setBusy(button, true, state.registering ? "Creating…" : "Signing in…");
  setNotice("");
  const body = {
    username: byId("username").value.trim(),
    password: byId("password").value
  };
  try {
    const result = await request(state.registering ? "/auth/register" : "/auth/login", {
      method: "POST", body: JSON.stringify(body)
    });
    if (!result.token || (result.user && result.user.role !== "FARMER")) {
      throw new Error("This screen is for farmer accounts. Use the appropriate staff console.");
    }
    sessionStorage.setItem(TOKEN_KEY, result.token);
    byId("password").value = "";
    showFarmerApp();
    setNotice("Signed in. Select a crop and the symptoms you observed.");
  } catch (error) {
    setNotice(error.message, "error");
  } finally {
    setBusy(button, false);
  }
});

byId("crop-select").addEventListener("change", (event) => {
  resultsPanel.hidden = true;
  loadSymptoms(event.target.value);
});

byId("analysis-form").addEventListener("submit", async (event) => {
  event.preventDefault();
  const cropId = Number(byId("crop-select").value);
  const symptomIds = Array.from(document.querySelectorAll("input[name='symptom_ids']:checked"),
    (input) => Number(input.value));
  if (!cropId || symptomIds.length === 0) {
    setNotice("Choose a crop and at least one symptom before submitting.", "error");
    return;
  }
  const button = byId("analyze-button");
  setBusy(button, true, "Checking rules…");
  setNotice("");
  try {
    const result = await request("/analysis", {
      method: "POST", body: JSON.stringify({ crop_id: cropId, symptom_ids: symptomIds })
    });
    renderResults(result.results || []);
    setNotice(result.results && result.results.length
      ? "These results show rule matches, not diagnostic certainty."
      : "No rule matched. Please consult a qualified local agricultural expert.",
      result.results && result.results.length ? "info" : "empty");
  } catch (error) {
    setNotice(error.message, "error");
  } finally {
    setBusy(button, false);
  }
});

async function loadHistory() {
  const list = byId("history-list");
  list.replaceChildren();
  const loading = document.createElement("p");
  loading.className = "empty-state";
  loading.textContent = "Loading your history…";
  list.append(loading);
  try {
    const data = await request("/analysis/history");
    const entries = Array.isArray(data.analyses) ? data.analyses : data;
    list.replaceChildren();
    if (!entries.length) {
      const empty = document.createElement("p");
      empty.className = "empty-state";
      empty.textContent = "You have no saved analyses yet.";
      list.append(empty);
      return;
    }
    for (const entry of entries) {
      const card = document.createElement("article");
      card.className = "history-card";
      const title = document.createElement("h3");
      const crop = state.crops.find((item) => Number(item.id) === Number(entry.crop_id));
      title.textContent = crop ? crop.name : `Crop ${entry.crop_id}`;
      const date = document.createElement("p");
      date.className = "field-help";
      date.textContent = entry.created_at || "Saved analysis";
      card.append(title, date);
      for (const result of entry.results || []) {
        const summary = document.createElement("p");
        summary.textContent = `${result.problem.name}: ${result.score.matched}/${result.score.required} symptoms matched`;
        card.append(summary);
      }
      if (!(entry.results || []).length) {
        const noMatch = document.createElement("p");
        noMatch.textContent = "No matching rule was found for this analysis.";
        card.append(noMatch);
      }
      list.append(card);
    }
  } catch (error) {
    list.replaceChildren();
    const failed = document.createElement("p");
    failed.className = "empty-state";
    failed.textContent = error.message;
    list.append(failed);
  }
}

byId("history-button").addEventListener("click", async () => {
  historyPanel.hidden = false;
  analysisPanel.hidden = true;
  resultsPanel.hidden = true;
  setNotice("");
  await loadHistory();
});

byId("close-history-button").addEventListener("click", () => {
  historyPanel.hidden = true;
  analysisPanel.hidden = false;
});

byId("sign-out-button").addEventListener("click", async () => {
  try { await request("/auth/logout", { method: "POST" }); }
  catch { /* Clear this browser session even if the API is unreachable. */ }
  showSignedOut();
  setNotice("You have signed out.");
});

if (sessionStorage.getItem(TOKEN_KEY)) showFarmerApp();
