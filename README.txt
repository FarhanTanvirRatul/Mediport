MEDIPORT - C / CODE::BLOCKS PROJECT
===================================

HOW TO OPEN AND RUN
-------------------
1. Extract the complete ZIP file.
2. Open the Mediport_Modular folder.
3. Open Mediport.cbp in Code::Blocks (do not open a .c file by itself).
4. Choose Build -> Build, then Build -> Run (or press F9).
5. Keep the working directory set to this Mediport_Modular folder so the .txt data files stay beside the program.

Alternative: if GCC/MinGW is available in PATH, double-click RUN_MEDIPORT.bat.
The project uses C99 and GCC. It contains one main() function in system_module.c and separate modules for the three members.

DEFAULT ADMIN LOGIN
-------------------
Username: admin
Password: admin123
The Admin password is checked using MD5 in system_module.c.

PHARMACY DIRECTORY AND REGISTRATION
-----------------------------------
The previous 45-entry demo pharmacy directory has been removed. No pharmacy
account or old pharmacy-name/location assignment is preloaded. A new owner can
choose one of six suggested pharmacy names (Tanshi, Ratul, Rokeya, Nahar, Moon,
Raihan) or enter another name, then enter one of the 15 original locations or
a new location. Each owner chooses a unique username and password. Admin
approval is required before the pharmacy appears in customer search.

LOCATIONS
---------
1. Dattapara
2. Baro Bazar
3. Changoan
4. Khagan
5. Charabag
6. Akran
7. Tork Fashion
8. YKSG-1
9. YKSG-2
10. YKSG-3
11. Savar
12. RASG-1
13. RASG-2
14. RASG-3
15. Kumkumari

CUSTOMER
--------
- Customer registration, login and forgot-password reset.
- Passwords are stored as MD5 hashes; password recovery requires the hint and then a new password.
- Search pharmacies by location and search medicines directly.
- Cart, checkout, order history, medicine requests, notifications and rider ratings.
- Fixed delivery charges: Cycle Tk 30 / 30 minutes, Bike Tk 50 / 20 minutes, Drone Tk 70 / 10 minutes.

PHARMACY OWNER
--------------
- Owner registration, login and forgot-password reset.
- Empty passwords are rejected before MD5 hashing.
- All new owner accounts start PENDING and require Admin approval.
- Pharmacy Management separates Pharmacy Requests, Approved Pharmacies and Rejected Pharmacies.
- Add, update and delete inventory; view customer orders, requests, notifications and business reports.
- Owner receives a notification when a customer places an order.
- Owner sends delivery requests to approved, available riders in the same pharmacy location.
- Owner notifications show which Rider accepted or rejected each request.
- Owner can view the rider assignment and delivery status.

DELIVERY RIDER
--------------
- No default rider account is created.
- Rider self-registration collects username, name, phone, password, password hint and location.
- New riders remain PENDING until Admin approval. Only APPROVED riders can log in.
- Rider Management separates Rider Requests, Approved Riders and Rejected Riders.
- Rider notifications show the requesting Pharmacy, location and Order ID, and allow Accept/Reject actions directly from the notification bar.
- Owner notifications report which Rider accepted or rejected a request.
- A rider with an active delivery cannot accept another one; the first eligible rider to accept an order receives it.
- Rider collects medicine from the pharmacy, marks it PICKED_UP, then verifies the customer's order OTP to mark it DELIVERED.
- Customer and pharmacy owner can view the assignment/status in the application.
- Current automatic matching requires the rider and pharmacy to have the same location ID. Cross-location "nearby" matching needs an agreed nearby-location map; location IDs alone do not define geographic adjacency.

OTP FLOW
--------
- A unique 6-digit OTP is generated per delivery/order and shown on the checkout confirmation page and in the relevant Customer's Notifications.
- The OTP is private to that Customer; it is not shown in owner/rider/admin notifications or the rider dashboard.
- The assigned rider must enter the matching Order ID and Customer OTP to complete delivery.
- The OTP storage/generation remains a classroom simulation, not production-grade security.

ADMIN
-----
- Default login: admin / admin123.
- Pharmacy Management: Pharmacy Requests, Approved Pharmacies and Rejected Pharmacies.
- Rider Management: Rider Requests, Approved Riders and Rejected Riders.
- Requests are selected by ID; decisions are saved and the user receives an in-app notification.
- Admin Dashboard also provides Mediport AI with live operational context.

LLAMA AI ASSISTANT
------------------
- The assistant is named Mediport AI.
- It connects to a locally running llama.cpp server at http://127.0.0.1:8080.
- Start the local server before selecting Mediport AI:
  ./build/bin/llama-server -m models/qwen2.5-0.5b-instruct-q4_k_m.gguf --host 127.0.0.1 --port 8080 -c 4096
- The application sends role-appropriate live Mediport data as context to the local model.
- AI supports continuous questions; enter 0 to return to the calling menu.
- Admin context includes registration/approval status, customer accounts, orders, inventory, delivery status and request records, with credentials and OTP values excluded.
- No Groq account, cloud API key or llama_config.txt is required.
- The local server must be reachable from Windows at http://127.0.0.1:8080.
- Mediport's core functions continue to work when the AI server is unavailable.

DATA RESET / PRESERVED DATA
---------------------------
- Customer, Pharmacy Owner and Rider account files start empty. Owner approval,
  rider registration, notification, medicine-request, rider-request and feedback
  files start empty so the Admin lists show no legacy requests or approvals.
- The old 45-pharmacy demo directory and old owner-to-location assignments are
  removed; no directory pharmacies are auto-created at startup.
- The original 15 locations remain. New pharmacy locations entered by owners are
  added dynamically to the location list.
- Existing medicine names, selling prices, cost prices and stock quantities are
  preserved. Since the old owners and directory were removed, those old stock
  rows are detached and labelled Unassigned Stock; they are not customer-visible
  or attached to a new owner automatically.
- Existing transaction facts are retained with the former owner identifier
  detached. The delivery/OTP flow remains the existing checkout -> customer OTP
  -> rider pickup -> Order ID + OTP verification process.
- Original Admin account and local Llama configuration are preserved.

THREE-MEMBER MODULE DIVISION
----------------------------
Member 1 - customer_module.c / customer.h
Customer registration/login, medicine search, cart, checkout, order history, medicine requests, notifications and rider rating.

Member 2 - pharmacy_module.c / pharmacy.h
Pharmacy owner registration/login, password recovery, inventory, owner orders, medicine requests, delivery dispatch, delivery status and business reports.

Member 3 - system_module.c / system.h / features.h
Single application entry point, shared data, main menu, Admin, Rider portal, delivery assignment, OTP verification, notifications, transaction ledger and Llama AI integration.

Shared utility - md5.c / md5.h
MD5 password hashing used by the modules.

BUILD VALIDATION
----------------
The source files compile together with:
gcc -std=c99 -Wall -Wextra system_module.c customer_module.c pharmacy_module.c md5.c -o Mediport.exe

SECURITY / PROJECT LIMITATIONS
------------------------------
- MD5 is included to meet the coursework requirement, but it is obsolete and not suitable for production password storage.
- Admin credentials are a classroom default and should be changed outside a classroom demonstration.
- Payment and delivery are simulations; the console program does not collect real payments or arrange physical delivery.
