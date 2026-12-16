# 🔑 KeyForge

A local password manager written in **C++**, with two ways to use it: a **command-line app** and a **browser-based web UI** served by a built-in C++ HTTP server. Your credentials are stored in an encrypted vault file on your own machine, protected by a single master password. Nothing is sent to the cloud.

> **Note:** KeyForge is a learning / portfolio project. See [Security notes](#security-notes) before storing real passwords in it.

---

## Features

- **Master password** protection, with a salted and iterated hash, created on first run
- **Encrypted vault file** (`vault.dat`) with automatic `.bak` backup on every save
- **Full CRUD** for credentials: add, view, update, delete
- **Search** by website or username (case-insensitive, partial match)
- **Categories**: Social, Banking, Work, Other
- **Password generator**: length 4 to 64, optional uppercase, digits, and symbols
- **Password strength checker**: score out of 7, a label (Weak / Medium / Strong / Very Strong), and tips
- **Duplicate prevention** for the same website and username
- **Change master password** and re-encrypt the vault
- **Web UI** with live strength bar, show/copy password, and auto-lock after 1, 5, or 10 minutes
- **Login lockout** in the web server: 3 wrong attempts triggers a 30-second lock
- **Unit-style test programs** for each core module

---

## Project structure

```
KeyForge/
├── core/                  # Core library, shared by the CLI and the server
│   ├── Credential.*       # Credential data model (website, username, password, category, date)
│   ├── Encryptor.*        # Cipher base class, XOR and Caesar ciphers, hex helpers
│   ├── FileManager.*      # Reads and writes the encrypted vault file
│   ├── MasterAuth.*       # Master password setup and verification (salted hash)
│   ├── VaultManager.*     # Lock/unlock and CRUD/search over the vault
│   ├── PasswordGenerator.*# Random password generation
│   ├── StrengthChecker.*  # Password strength scoring
│   └── Exceptions.h       # AuthException, FileException
├── server/
│   ├── ApiServer.*        # REST API + static file server
│   ├── httplib.h          # cpp-httplib (bundled, header-only)
│   └── json.hpp           # nlohmann/json (bundled, header-only)
├── web/                   # Browser frontend (index.html, app.js, style.css)
├── tests/                 # Small test programs for each module
├── main.cpp               # Command-line app
└── main_server.cpp        # Entry point for the web server (127.0.0.1:8080)
```

---

## Requirements

- A C++ compiler with C++11 or newer support (`g++` or `clang++`; tested with C++17)
- No other dependencies: `cpp-httplib` and `nlohmann/json` are bundled in `server/`
- On Windows with MinGW, add `-lws2_32` when building the server

---

## Build

Run these from the project root.

**Command-line app**

```bash
g++ -std=c++17 main.cpp core/*.cpp -Icore -o keyforge
```

**Web server**

```bash
g++ -std=c++17 main_server.cpp server/ApiServer.cpp core/*.cpp -Icore -Iserver -pthread -o keyforge_server
```

---

## Usage

### Command-line app

```bash
./keyforge
```

On first run you'll be asked to create a master password (minimum 6 characters). After that you get this menu:

```
1. Add credential
2. View all
3. Search
4. Update
5. Delete
6. Generate password
7. Check password strength
8. Change master password
9. Exit
```

You have 3 attempts to enter the master password. Leave the password empty when adding an entry to have one generated for you.

### Web UI

Run the server **from the project root** (it serves files from `./web`):

```bash
./keyforge_server
```

Then open **http://127.0.0.1:8080** in your browser. The server only listens on `127.0.0.1`, so it is reachable from your own computer only.

The CLI and the web server use the same `master.dat` and `vault.dat` files, so they share one vault.

### REST API

| Method | Endpoint | Auth | Description |
|--------|----------|:----:|-------------|
| GET | `/api/status` | No | Whether a master password exists and whether the vault is unlocked |
| POST | `/api/setup` | No | Create the master password |
| POST | `/api/login` | No | Log in, returns a session token |
| POST | `/api/logout` | Yes | Lock the vault |
| GET | `/api/credentials?q=&category=` | Yes | List or search entries (passwords are not included) |
| POST | `/api/credentials` | Yes | Add an entry |
| PUT | `/api/credentials/{id}` | Yes | Update an entry |
| DELETE | `/api/credentials/{id}` | Yes | Delete an entry |
| GET | `/api/credentials/{id}/reveal` | Yes | Get one entry's password |
| GET | `/api/generate?length=&upper=&digits=&symbols=` | No | Generate a password |
| POST | `/api/strength` | No | Rate a password |
| POST | `/api/master/change` | Yes | Change the master password |

Authenticated requests send the session token in an `X-Token` header.

---

## How it works

1. **Master password**: stored in `master.dat` as `salt:hash`. The hash is a salted, 1000-round djb2 loop.
2. **Vault**: each credential is serialized as `website|username|password|category|date`. The whole list is prefixed with a `KEYFORGE` header, encrypted with the master password as the key, and written to `vault.dat` as hex.
3. **Unlocking**: the vault file is decrypted with the entered password. If the header doesn't match, the password is wrong.
4. **Web mode**: the C++ server keeps the vault unlocked in memory, issues a random session token on login, and the frontend keeps that token in memory only (never in `localStorage`).

---

## Testing

Each module has a small test program in `tests/`. Build and run one like this:

```bash
g++ -std=c++17 tests/test_vault.cpp core/*.cpp -Icore -o test_vault && ./test_vault
```

Available tests: `test_auth`, `test_credential`, `test_encryptor`, `test_filemanager`, `test_utils`, `test_vault`, and `test_server_hello` (needs `-Iserver -pthread`).

---

## Security notes

KeyForge is built for learning, and a few design choices are **not suitable for protecting real secrets**:

- The vault uses a **repeating-key XOR cipher**, which is not real encryption and can be broken with known-plaintext attacks.
- The master password is hashed with **djb2**, a fast non-cryptographic hash, not a password hashing function like Argon2, bcrypt, or scrypt.
- The master password is used directly as the encryption key, with no key derivation step.
- Passwords are generated with `mt19937` (seeded from `random_device`), which is not a cryptographically secure generator.
- The web API runs over plain HTTP on localhost with a single global session token.
- Fields cannot contain the `|` character, since it is the file separator.

**Suggested upgrades:** AES-256-GCM via libsodium or OpenSSL, Argon2id for the master password and key derivation, and a CSPRNG for password generation.

---

## Repository hygiene

Before publishing, consider removing the compiled binaries (`*.exe`, `keyforge_server`, `test_server_hello`) and `master.dat` from version control and adding a `.gitignore`:

```gitignore
*.exe
keyforge
keyforge_server
test_*
!tests/
master.dat
vault.dat
vault.dat.bak
```

---

## License

Add a license of your choice (for example MIT) before sharing publicly.
