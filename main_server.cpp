#include "ApiServer.h"

int main() {
    ApiServer server("vault.dat", "master.dat");
    server.run("127.0.0.1", 8080);     // 127.0.0.1 = this computer only
    return 0;
}