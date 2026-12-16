#ifndef APISERVER_H
#define APISERVER_H

#include <string>
#include <mutex>
#include <ctime>
#include "httplib.h"
#include "VaultManager.h"
#include "MasterAuth.h"

class ApiServer {
private:
    // "pointer to a member function that handles a request"
    typedef void (ApiServer::*Method)(const httplib::Request&, httplib::Response&);

    httplib::Server svr;
    VaultManager vault;
    MasterAuth auth;
    std::string token;        // current session token (empty = nobody logged in)
    int failedAttempts;
    time_t lockedUntil;
    std::mutex mtx;

    bool isAuthorized(const httplib::Request& req) const;
    void addRoute(const std::string& httpMethod, const std::string& path,
                  bool needsAuth, Method handler);
    void setupRoutes();

    // one function per route
    void handleStatus(const httplib::Request& req, httplib::Response& res);
    void handleSetup(const httplib::Request& req, httplib::Response& res);
    void handleLogin(const httplib::Request& req, httplib::Response& res);
    void handleLogout(const httplib::Request& req, httplib::Response& res);
    void handleList(const httplib::Request& req, httplib::Response& res);
    void handleAdd(const httplib::Request& req, httplib::Response& res);
    void handleUpdate(const httplib::Request& req, httplib::Response& res);
    void handleDelete(const httplib::Request& req, httplib::Response& res);
    void handleReveal(const httplib::Request& req, httplib::Response& res);
    void handleGenerate(const httplib::Request& req, httplib::Response& res);
    void handleStrength(const httplib::Request& req, httplib::Response& res);
    void handleChangeMaster(const httplib::Request& req, httplib::Response& res);

public:
    ApiServer(std::string vaultFile, std::string masterFile);
    void run(const std::string& host, int port);
};

#endif