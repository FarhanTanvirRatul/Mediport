# Mediport AI 💊

**Mediport AI** is a modular, menu-driven pharmacy and medicine management system developed in **C** as a university coursework project. It connects customers, pharmacy owners, delivery riders, and an administrator through a simulated medicine ordering and delivery workflow, with a locally hosted Llama-based AI assistant.

## Features

### Customer Portal
- Customer registration, login, and password recovery
- Search pharmacies by location and search medicines
- Add medicines to cart and checkout
- View order history and delivery status
- Submit medicine requests
- Receive notifications and rate delivery riders

### Pharmacy Owner Portal
- Register and log in as a pharmacy owner
- Admin approval required before a pharmacy becomes available to customers
- Add, update, and remove medicine inventory
- View customer orders and medicine requests
- Dispatch delivery requests to approved riders in the same location
- View notifications, rider responses, delivery status, and business reports

### Delivery Rider Portal
- Rider self-registration with location and account details
- Admin approval before login
- View and accept or reject delivery requests through notifications
- Update delivery status after collecting the order
- Confirm delivery using the customer's order ID and OTP

### Admin Portal
- Manage pharmacy registration requests and approval status
- Manage rider registration requests and approval status
- View operational records through the admin dashboard
- Access the Mediport AI assistant

### Mediport AI
- Local AI assistant powered by a `llama.cpp` server
- Uses role-appropriate Mediport operational context
- Supports follow-up questions during the session
- Core application features remain usable if the AI server is unavailable

## Technologies

- **C (C99)**
- **Code::Blocks project**
- **GCC / MinGW**
- **File-based storage** using text files
- **MD5 hashing** for coursework account-password handling
- **curl.exe** for local AI server requests
- **llama.cpp** with the Qwen2.5 0.5B Instruct model (local setup)

## Project Structure

```text
Mediport_Modular/
├── Mediport.cbp
├── system_module.c
├── system.h
├── features.h
├── customer_module.c
├── customer.h
├── pharmacy_module.c
├── pharmacy.h
├── md5.c
├── md5.h
├── mediport_inventory.txt
├── mediport_transactions.txt
├── mediport_customers.txt
├── mediport_owners.txt
├── mediport_riders.txt
├── mediport_notifications.txt
├── mediport_deliveries.txt
├── mediport_medicine_requests.txt
├── mediport_rider_requests.txt
├── mediport_owner_status.txt
├── mediport_demo_orders.txt
├── mediport_rider_feedback.txt
├── RUN_MEDIPORT.bat
├── QUICK_START.txt
└── MEDIPORT_AI_SETUP.txt
```

### Module Responsibilities

| Module | Responsibility |
|---|---|
| `customer_module.c` / `customer.h` | Customer accounts, medicine and pharmacy search, cart, checkout, order history, requests, notifications, and rider ratings |
| `pharmacy_module.c` / `pharmacy.h` | Owner accounts, inventory, orders, medicine requests, delivery dispatch, delivery status, and business reports |
| `system_module.c` / `system.h` / `features.h` | Main application, shared data, Admin, Rider portal, delivery assignment, OTP verification, notifications, transaction ledger, and AI integration |
| `md5.c` / `md5.h` | Shared MD5 hashing utility |

## Getting Started

### Option 1: Code::Blocks
1. Download or clone this repository.
2. Extract the project if downloaded as a ZIP.
3. Keep the source, header, data, and configuration files together inside `Mediport_Modular`.
4. Open **`Mediport.cbp`** in Code::Blocks. Do not open an individual `.c` file as the project.
5. Select **Build → Rebuild**.
6. Run the program using **Build → Run** or press **F9**.
7. Keep the working directory set to the `Mediport_Modular` folder so the text data files are available.

### Option 2: GCC / MinGW
From the `Mediport_Modular` directory, compile with:

```bash
gcc -std=c99 -Wall -Wextra system_module.c customer_module.c pharmacy_module.c md5.c -o Mediport.exe
```

On Windows, you can also run the included `RUN_MEDIPORT.bat` if GCC/MinGW is available in your PATH.

## Default Admin Account

| Username | Password |
|---|---|
| `admin` | `admin123` |

> This is a classroom/demo default. Change it before any real deployment.

## Mediport AI Setup

Mediport AI connects to a locally running `llama.cpp` server at:

```text
http://127.0.0.1:8080/v1/chat/completions
```

Example server command (run from your existing llama.cpp setup in Ubuntu/WSL):

```bash
cd ~/llama.cpp-full
./build/bin/llama-server -m models/qwen2.5-0.5b-instruct-q4_k_m.gguf --host 127.0.0.1 --port 8080 -c 4096
```

Keep the server terminal running while using the AI feature. From Windows, check the server health at:

```text
http://127.0.0.1:8080/health
```

The expected response is:

```json
{"status":"ok"}
```

The model file and `llama-server` executable are **not included** in this repository. Refer to `MEDIPORT_AI_SETUP.txt` for setup and connection troubleshooting. No cloud API key is required for the configured local setup.

## Delivery Workflow

1. A customer places an order and receives a six-digit order OTP.
2. The pharmacy owner sends a delivery request to an approved, available rider in the same location.
3. The rider accepts the request and is assigned to the order.
4. The rider collects the medicine and marks it as picked up.
5. The rider enters the matching Order ID and customer's OTP to confirm delivery.
6. The order status is updated and visible in the application.

## Testing

The project includes a `TEST_REPORT.txt` documenting build and feature checks. The modular source was reported to compile with GCC using strict warning flags, and core registration, approval, delivery assignment, and OTP workflow checks passed in the documented test environment.

A live local Llama response and a Windows Code::Blocks build should be verified on the target machine.

## Limitations & Security Notes

- This is a **C console-based academic simulation**, not a production pharmacy or delivery service.
- Payments and physical delivery are simulated; the program does not process real payments or arrange real deliveries.
- MD5 is obsolete and unsuitable for production password storage. It is used here for coursework compatibility.
- The default Admin credentials should not be used in a real deployment.
- Delivery OTP handling is part of the classroom simulation and is not production-grade security.
- Automatic rider matching currently requires the rider and pharmacy to share the same location ID.

## Team

This project is organized into three member modules:

- **Member 1:** Customer Module
- **Member 2:** Pharmacy Owner Module
- **Member 3:** System, Admin, Rider, Delivery, and AI Integration

## License

No license has been specified yet. Add a license file if you plan to publish or distribute this project publicly.
