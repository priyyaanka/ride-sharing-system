# 🚕 Ride Sharing System

A console-based Ride Sharing System developed using **C++**. The project simulates the core operations of a ride-booking platform, including passenger and driver management, ride requests, driver matching, fare calculation, wallet management, and ride history.

## ✨ Features

- **Passenger Management:** Register, log in, and manage passenger accounts.
- **Driver Management:** Register drivers and manage their availability.
- **Ride Booking:** Enter pickup and drop locations to request a ride.
- **Smart Driver Matching:** Match passengers with available and affordable drivers using a priority queue (min-heap).
- **Fare Calculation:** Calculate fares based on simulated distance and vehicle-specific rates.
- **Wallet Management:** Add funds and deduct ride fares automatically.
- **Ride History:** Store and view previous ride records.
- **Data Persistence:** Save passenger, driver, and ride information using file handling.
- **Input Validation:** Validate user inputs and handle invalid entries.

## 🛠️ Technologies Used

- C++
- Object-Oriented Programming (OOP)
- Standard Template Library (STL)
- File Handling
- Data Structures and Algorithms

## 🧠 Data Structures Implemented

| Data Structure | Usage |
|---|---|
| `unordered_map` | Store and retrieve passenger and driver records |
| `priority_queue` | Select the best available driver |
| `queue` | Process ride requests in FIFO order |
| `vector` | Store vehicle catalog |
| Linked List | Maintain ride history |

## 🚘 Vehicle Categories

| Vehicle | Capacity | Fare per km |
|---|---:|---:|
| Bike | 1 | 50 |
| Auto | 3 | 70 |
| Sedan | 4 | 90 |
| SUV | 6 | 120 |

*Fare rates are configurable in the source code.*

## 📍 Distance and Fare Calculation

The project uses a simulated location-coordinate system. Location names are converted into stable coordinates using a hash function.

The distance is calculated from the difference between the simulated coordinates.

**Fare Formula:**

`Fare = Distance × Vehicle Fare per km`

This is a simulation and does not use real GPS or map-based routing.

## ⚙️ How to Run

### Prerequisites
- C++ compiler supporting C++17
- VS Code or any C++ IDE

### Compile

```bash
g++ -std=c++17 ride_sharing.cpp -o ride_sharing
```

### Run on Windows

```bash
.\ride_sharing.exe
```

### Run on Linux / macOS

```bash
./ride_sharing
```

## 📂 Project Structure

```text
RIDE_SHARING/
│
├── ride_sharing.cpp
├── drivers.txt
├── passengers.txt
├── ride_history.txt
├── .gitignore
└── README.md
```

The text files are used to store application data. They are created or updated by the application.

## 🎯 Learning Outcomes

Through this project, I explored:

- Applying OOP concepts to a real-world-inspired application.
- Implementing STL data structures.
- Using priority queues for driver selection.
- Managing persistent data through file handling.
- Implementing input validation and basic error handling.

## 🚀 Future Improvements

- Integrate real GPS and map-based distance calculation.
- Add a graphical user interface.
- Implement real-time ride tracking.
- Add secure authentication and password management.
- Introduce a database for persistent storage.

---

**Developed as a C++ project to explore Object-Oriented Programming, Data Structures, and practical problem-solving.**