#include <iostream>
#include "httplib.h"
#include "json.hpp"
using namespace std;
using json = nlohmann::json;

int main() {
    httplib::Server svr;

    // GET /hello -> returns JSON
    svr.Get("/hello", [](const httplib::Request&, httplib::Response& res) {
        json j = {{"message", "Hello from KeyForge"}, {"version", 1}};
        res.set_content(j.dump(), "application/json");
    });

    // POST /echo -> sends back whatever JSON it received
    svr.Post("/echo", [](const httplib::Request& req, httplib::Response& res) {
        try {
            json in = json::parse(req.body);
            json out = {{"you_sent", in}};
            res.set_content(out.dump(), "application/json");
        } catch (const json::exception&) {
            res.status = 400;
            res.set_content("{\"error\":\"bad json\"}", "application/json");
        }
    });

    cout << "Open http://127.0.0.1:8080/hello in your browser" << endl;
    svr.listen("127.0.0.1", 8080);
    return 0;
}
