# ARM-Microcontroller-Based-Secure-RFID-Employee-Attendance-and-Access-Management-System

Developed an ARM7 LPC2129-based RFID attendance system that authenticates employees, marks authorized users as present, displays attendance details via UART, and automatically stores attendance records with date and time in a log file.

ARM Microcontroller-Based Secure RFID Employee Attendance and Access Management System


📌 Project Overview

This project implements an RFID-based employee attendance and access management system using an ARM microcontroller. It automates employee identification and attendance recording using unique RFID cards.

The RFID reader detects the employee's card ID and sends it to the ARM7 LPC2129 microcontroller for authentication. If the employee is authorized, the system marks the employee as PRESENT. The attendance details, including date and time, are transmitted through UART to a Linux-based application, which displays the attendance information in the terminal and automatically stores it in a log file.


🎯 Objectives

Automate employee attendance recording.

Authenticate employees using unique RFID cards.

Reduce manual attendance errors and proxy attendance.

Record attendance with date and time.

Transfer attendance data through UART communication.

Maintain attendance records in a Linux log file.

🛠️ Hardware Requirements

ARM7 LPC2129 Microcontroller

EM-18 RFID Reader

RFID Cards/Tags

RTC Module (DS1307)

Rydholabz Development Board

USB-to-UART Interface (if required)


💻 Software Requirements

Embedded C

Keil µVision 5

Linux Operating System

GCC Compiler

UART Serial Communication

Linux File Handling


⚙️ System Architecture

RFID Reader → ARM7 LPC2129 → UART Communication → Linux Application → Attendance Log File

Block diagram

   RFID Card / Tag
   
          |
          v
   EM-18 RFID Reader
   
          |
          | RFID Card ID
          v
 ARM7 LPC2129 Microcontroller
 
          ^
          |
    RTC DS1307
    
   (Date & Time)
   
          |
          v
	  
Employee Authentication

          |
   +------+------+
   |             |
   v             v
   
Authorized Unauthorized | | v v Mark Attendance Access Denied as PRESENT | v UART Communication | v Linux Application | +------------------+ |
| v v Display Attendance Save Attendance in Terminal in Log File



🔄 Working Principle

Each employee is assigned a unique RFID card.

The RFID reader detects the card and reads its unique ID.

The ARM7 LPC2129 receives the RFID data.

The microcontroller checks the card ID against authorized employee records.

If authentication is successful, the employee is marked as PRESENT.

The system retrieves the date and time from the RTC module.

Attendance information is transmitted to the Linux application through UART.

The Linux application displays the attendance details in the terminal.

Attendance records are automatically saved in a log file.

⚡ Interrupt Handling

UART receive interrupts can be used to handle incoming serial data efficiently. When data is received, the UART interrupt triggers the ISR, which reads and stores the received data for further processing.

🐧 Linux Application Execution

Step 1: Compile the Linux C program

gcc attendance.c -o attendance

Step 2: Execute the program

./attendance

Step 3: View attendance records

cat attendance.log

Step 4: Monitor live attendance updates

tail -f attendance.log

📂 Project Structure

RFID-Attendance-System/

│

├── ARM7/

│   ├── main.c

│   └── UART_Driver.c

│

├── Linux/

│   ├── attendance.c

│   └── attendance.log

│

├── Documentation/

│   └── Project_Report.pdf

│

└── README.md


📊 Expected Output

RFID Employee Attendance System

Employee ID: 101

Authentication: SUCCESS

Attendance Status: PRESENT

Date: DD/MM/YYYY

Time: HH:MM:SS

Attendance saved successfully!

🚀 Future Enhancements

Cloud-based attendance monitoring.

Mobile application notifications.

Employee payroll integration.

Remote attendance report generation.

Enhanced access control and security.

👨‍💻 Project Team

Name	Student ID

Omkar Devendra Sugur	V25BE11O2

Konka Bala Ganesh	V25BE11K5

K. Amrutha	V25BE11K9

Kondraju Thriveni	V25BE11K6


📚 References

NXP LPC2129 Datasheet and User Manual.

EM-18 RFID Reader Module Technical Datasheet.

Deshmukh, A. & Pawar, N. (2020). RFID-Based Attendance System Using ARM7 (LPC2129).

Mehra, P., Kumar, S. & Joshi, R. (2019). Design and Implementation of RFID-Based Smart Attendance System.

Project Domain: Embedded Systems | ARM7 | RFID | Embedded C | UART | Linux

