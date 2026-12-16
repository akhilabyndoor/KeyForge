#include "ApiServer.h"
#include "json.hpp"
#include "StrengthChecker.h"
#include "PasswordGenerator.h"
#include "Exceptions.h"
#include <iostream>
#include <map>
#include <vector>
using namespace std;
using json = nlohmann::json;

// ================= small helpers (private to this file) =================
static void sendJson(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

static void sendError(httplib::Response& res, int status, const string& message) {
    sendJson(res, status, json{{"error", message}});
}

// reads the request body as a JSON object
static json parseBody(const httplib::Request& req) {
    json j = json::parse(req.body);          // throws if it is not valid JSON
    if (!j.is_object())
        throw invalid_argument("Request body must be a JSON object");
    return j;
}

// reads a text field, returns "" if missing or not text
static string field(const json& j, const string& key) {
    if (j.contains(key) && j[key].is_string())
        return j[key].get<string>();
    return "";
}

// the number captured by (\d+) in the route
static int idFrom(const httplib::Request& req) {
    try { return stoi(req.matches[1].str()); }
    catch (...) { throw out_of_range("Invalid entry number"); }
}

static int intParam(const httplib::Request& req, const string& name, int fallback) {
    if (!req.has_param(name)) return fallback;
    try { return stoi(req.get_param_value(name)); }
    catch (...) { throw invalid_argument(name + " must be a number"); }
}

// ?upper=0 means off, anything else (or missing) means on
static bool flagParam(const httplib::Request& req, const string& name) {
    if (!req.has_param(name)) return true;
    return req.get_param_value(name) != "0";
}

static json strengthToJson(const StrengthResult& r) {
    return json{{"score", r.score}, {"label", r.label}, {"tips", r.tips}};
}

// NOTE: the password is deliberately NOT included here
static json entryToJson(int id, const Credential& c) {
    StrengthResult s = StrengthChecker::check(c.getPassword());
    return json{{"id", id}, {"website", c.getWebsite()}, {"username", c.getUsername()},
                {"category", c.getCategory()}, {"dateAdded", c.getDateAdded()},
                {"strength", s.label}, {"score", s.score}};
}

// ================= setup =================
ApiServer::ApiServer(string vaultFile, string masterFile)
    : vault(vaultFile), auth(masterFile) {
    failedAttempts = 0;
    lockedUntil = 0;
    setupRoutes();
}

bool ApiServer::isAuthorized(const httplib::Request& req) const {
    string sent = req.get_header_value("X-Token");
    return !token.empty() && sent == token && vault.isUnlocked();
}

// wraps a handler: lock, check login, convert exceptions to status codes
void ApiServer::addRoute(const string& httpMethod, const string& path,
                         bool needsAuth, Method handler) {
    httplib::Server::Handler wrapped =
        [this, needsAuth, handler](const httplib::Request& req, httplib::Response& res) {
            lock_guard<mutex> lock(mtx);       // one request at a time
            try {
                if (needsAuth && !isAuthorized(req)) {
                    sendError(res, 401, "Not logged in");
                    return;
                }
                (this->*handler)(req, res);    // call the real handler
            }
            catch (const AuthException& e)    { sendError(res, 401, e.what()); }
            catch (const FileException& e)    { sendError(res, 500, e.what()); }
            catch (const invalid_argument& e) { sendError(res, 400, e.what()); }
            catch (const out_of_range& e)     { sendError(res, 404, e.what()); }
            catch (const json::exception&)    { sendError(res, 400, "Invalid JSON in request"); }
            catch (const exception& e)        { sendError(res, 500, e.what()); }
        };

    if (httpMethod == "GET") svr.Get(path, wrapped);
    else if (httpMethod == "POST") svr.Post(path, wrapped);
    else if (httpMethod == "PUT") svr.Put(path, wrapped);
    else if (httpMethod == "DELETE") svr.Delete(path, wrapped);
}

void ApiServer::setupRoutes() {
    addRoute("GET",    "/api/status",                      false, &ApiServer::handleStatus);
    addRoute("POST",   "/api/setup",                       false, &ApiServer::handleSetup);
    addRoute("POST",   "/api/login",                       false, &ApiServer::handleLogin);
    addRoute("POST",   "/api/logout",                      true,  &ApiServer::handleLogout);
    addRoute("GET",    "/api/credentials",                 true,  &ApiServer::handleList);
    addRoute("POST",   "/api/credentials",                 true,  &ApiServer::handleAdd);
    addRoute("PUT",    R"(/api/credentials/(\d+))",        true,  &ApiServer::handleUpdate);
    addRoute("DELETE", R"(/api/credentials/(\d+))",        true,  &ApiServer::handleDelete);
    addRoute("GET",    R"(/api/credentials/(\d+)/reveal)", true,  &ApiServer::handleReveal);
    addRoute("GET",    "/api/generate",                    false, &ApiServer::handleGenerate);
    addRoute("POST",   "/api/strength",                    false, &ApiServer::handleStrength);
    addRoute("POST",   "/api/master/change",               true,  &ApiServer::handleChangeMaster);

    // serve the frontend files from the web/ folder
    if (!svr.set_mount_point("/", "./web"))
        cout << "Warning: web/ folder not found. Run from the KeyForge root folder." << endl;
}

void ApiServer::run(const string& host, int port) {
    cout << "KeyForge server running at http://" << host << ":" << port << endl;
    cout << "Press Ctrl+C to stop." << endl;
    if (!svr.listen(host, port))
        cout << "Could not start the server. Is port " << port << " already in use?" << endl;
}

// ================= route handlers =================
void ApiServer::handleStatus(const httplib::Request& req, httplib::Response& res) {
    sendJson(res, 200, json{{"setup", auth.isSetUp()}, {"unlocked", isAuthorized(req)}});
}

void ApiServer::handleSetup(const httplib::Request& req, httplib::Response& res) {
    if (auth.isSetUp()) {
        sendError(res, 409, "Master password is already set");
        return;
    }
    json body = parseBody(req);
    string pw = field(body, "password");

    auth.setMasterPassword(pw);      // throws invalid_argument if too short
    vault.unlock(pw);
    token = PasswordGenerator::generate(32, true, true, false);
    sendJson(res, 201, json{{"token", token}});
}

void ApiServer::handleLogin(const httplib::Request& req, httplib::Response& res) {
    if (!auth.isSetUp()) {
        sendError(res, 400, "Master password is not set up yet");
        return;
    }
    time_t now = time(0);
    if (now < lockedUntil) {
        sendError(res, 429, "Too many wrong attempts. Try again in "
                            + to_string((long long)(lockedUntil - now)) + " seconds");
        return;
    }

    json body = parseBody(req);
    string pw = field(body, "password");

    if (!auth.verify(pw)) {
        failedAttempts++;
        if (failedAttempts >= 3) {
            failedAttempts = 0;
            lockedUntil = now + 30;
            sendError(res, 429, "Too many wrong attempts. Locked for 30 seconds");
        } else {
            sendError(res, 401, "Wrong password. "
                                + to_string(3 - failedAttempts) + " attempt(s) left");
        }
        return;
    }

    failedAttempts = 0;
    vault.unlock(pw);
    token = PasswordGenerator::generate(32, true, true, false);
    sendJson(res, 200, json{{"token", token}});
}

void ApiServer::handleLogout(const httplib::Request&, httplib::Response& res) {
    vault.lock();          // wipes the data and key from memory
    token.clear();
    sendJson(res, 200, json{{"ok", true}});
}

void ApiServer::handleList(const httplib::Request& req, httplib::Response& res) {
    string q = req.has_param("q") ? req.get_param_value("q") : "";
    string cat = req.has_param("category") ? req.get_param_value("category") : "";

    // summary numbers are for ALL entries, even when the list is filtered
    map<string, int> counts;
    int weak = 0;
    for (int i = 0; i < vault.count(); i++) {
        const Credential& c = vault.get(i);
        counts[c.getPassword()]++;
        if (StrengthChecker::check(c.getPassword()).label == "Weak") weak++;
    }
    int reused = 0;
    for (int i = 0; i < vault.count(); i++)
        if (counts[vault.get(i).getPassword()] > 1) reused++;

    vector<int> ids;
    if (q.empty()) {
        for (int i = 0; i < vault.count(); i++) ids.push_back(i);
    } else {
        ids = vault.search(q);
    }

    json items = json::array();
    for (size_t k = 0; k < ids.size(); k++) {
        const Credential& c = vault.get(ids[k]);
        if (!cat.empty() && c.getCategory() != cat) continue;
        items.push_back(entryToJson(ids[k], c));
    }

    json summary = {{"total", vault.count()}, {"weak", weak}, {"reused", reused}};
    sendJson(res, 200, json{{"items", items}, {"summary", summary}});
}

void ApiServer::handleAdd(const httplib::Request& req, httplib::Response& res) {
    json b = parseBody(req);
    vault.add(field(b, "website"), field(b, "username"),
              field(b, "password"), field(b, "category"));
    sendJson(res, 201, json{{"id", vault.count() - 1}});
}

void ApiServer::handleUpdate(const httplib::Request& req, httplib::Response& res) {
    int id = idFrom(req);
    json b = parseBody(req);
    string pass = field(b, "password");
    if (pass.empty())
        pass = vault.get(id).getPassword();     // empty = keep the old password
    vault.update(id, field(b, "website"), field(b, "username"),
                 pass, field(b, "category"));
    sendJson(res, 200, json{{"ok", true}});
}

void ApiServer::handleDelete(const httplib::Request& req, httplib::Response& res) {
    vault.remove(idFrom(req));
    sendJson(res, 200, json{{"ok", true}});
}

void ApiServer::handleReveal(const httplib::Request& req, httplib::Response& res) {
    sendJson(res, 200, json{{"password", vault.get(idFrom(req)).getPassword()}});
}

void ApiServer::handleGenerate(const httplib::Request& req, httplib::Response& res) {
    int len = intParam(req, "length", 16);
    string pw = PasswordGenerator::generate(len, flagParam(req, "upper"),
                                            flagParam(req, "digits"),
                                            flagParam(req, "symbols"));
    json out = strengthToJson(StrengthChecker::check(pw));
    out["password"] = pw;
    sendJson(res, 200, out);
}

void ApiServer::handleStrength(const httplib::Request& req, httplib::Response& res) {
    json b = parseBody(req);
    sendJson(res, 200, strengthToJson(StrengthChecker::check(field(b, "password"))));
}

void ApiServer::handleChangeMaster(const httplib::Request& req, httplib::Response& res) {
    json b = parseBody(req);
    string oldPw = field(b, "oldPassword");
    string newPw = field(b, "newPassword");

    if (!auth.verify(oldPw)) {
        sendError(res, 403, "Current master password is wrong");
        return;
    }
    if ((int)newPw.size() < MasterAuth::MIN_LENGTH)
        throw invalid_argument("New master password must be at least "
                               + to_string(MasterAuth::MIN_LENGTH) + " characters");

    vault.changeKey(newPw);            // re-encrypt the vault with the new key
    auth.setMasterPassword(newPw);     // store the new hash
    sendJson(res, 200, json{{"ok", true}});
}