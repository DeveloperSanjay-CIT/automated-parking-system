# Team 11: Automated Parking Space Detection and Allocation System

A console-based application developed purely in **C programming using basic concepts** to manage parking slots, track vehicle entry/exit timings, calculate duration-based parking fees, and generate daily utilization reports.

---

## Problem Statement

In crowded parking areas, drivers often spend considerable time searching for available parking spaces. Parking administrators may also face difficulties in tracking occupied spaces and vehicle entry and exit timings.

This C-based application manages parking slots and vehicle information by automatically detecting available spaces, preventing duplicate allocations, calculating parking charges based on parking duration, and generating daily utilization reports.

---

## Expected Outcomes Covered

| Outcome | Implementation |
| :--- | :--- |
| Display total, occupied, and available parking slots | Option `1` displays summary counts, occupancy percentage, a visual slot map, and a full slot table |
| Allocate parking slots to incoming vehicles | Option `2` supports both **Automatic Detection** (first available slot) and **Manual Slot Selection** |
| Prevent duplicate slot allocation | Checks slot occupancy before assigning and blocks duplicate registration numbers from parking twice |
| Record vehicle entry and exit times | Supports both **Current System Time** (`<time.h>`) and **Manual HH:MM input** for easy testing |
| Calculate parking charges based on duration | Option `3` calculates duration in minutes, rounds up to billable hours (minimum 1 hr), and prints a receipt |
| Generate daily parking utilization reports | Option `5` displays a full utilization report with peak occupancy and revenue, and saves it to `daily_report.txt` |

---

## C Programming Concepts Used

- **Structures (`struct`)** — `TimeStamp`, `ParkingSlot`, and `ParkingRecord`
- **Arrays** — Fixed-size arrays for parking slots and daily parking records
- **Functions** — Modular code separated by task
- **Loops & Conditionals** — `for`, `while`, `do-while`, `if-else`, `switch-case`
- **String Handling** — `strcmp`, `strcpy`, `fgets`, `strcspn`, `toupper`
- **Basic File Handling** — `fopen`, `fprintf`, `fclose` (`daily_report.txt` & `parking_log.txt`)
- **Standard Time Library** — `<time.h>` for date and automatic entry/exit timestamps

---

## Parking Configuration & Tariff

| Vehicle Type | Slots | Hourly Rate |
| :--- | :--- | :--- |
| Two-Wheeler | `S01` – `S05` (5 slots) | `Rs. 10.00 / hr` |
| Four-Wheeler | `S06` – `S10` (5 slots) | `Rs. 20.00 / hr` |

- Minimum billing duration: **1 hour** (partial hours are rounded up).
- Constants can be easily changed at the top of `parking_system.c`.

---

## How to Compile and Run

### Using GCC (Windows MinGW / Linux / macOS)

```bash
gcc parking_system.c -o parking_system
```

**Windows:**
```cmd
parking_system.exe
```

**Linux / macOS:**
```bash
./parking_system
```

---

## Project Structure

```text
automated-parking-system/
├── parking_system.c    # Complete C source code
├── README.md           # Project documentation
└── .gitignore          # Ignores compiled binaries and generated reports
```

Runtime files generated automatically:
- `daily_report.txt` — Daily parking utilization report (updated on Option `5` and on exit)
- `parking_log.txt` — Append-only log of completed vehicle exits and charges
