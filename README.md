# Elevator Simulation

[![Build and Test](https://github.com/YassouSensai/elevator-simulation/actions/workflows/ci.yml/badge.svg)](https://github.com/YassouSensai/elevator-simulation/actions/workflows/ci.yml)

A multithreaded elevator simulation written in C, using POSIX threads,
mutexes and semaphores to implement the producer-consumer pattern.

## Overview

The simulation models a single-passenger elevator operating
in a five-floor building.

Passengers arrive at random times and request transportation
between two different floors. The elevator processes their
requests while ensuring synchronized access to shared resources.

Originally developed as an academic project at CNAM, this project
was subsequently refactored to improve concurrency management,
error handling, code maintainability and portability.

## Features

- Multithreaded passenger and elevator simulation.
- Randomized passenger arrival times and destinations.
- Producer-consumer synchronization using POSIX semaphores.
- Thread-safe access to shared resources.
- Graceful thread termination and resource cleanup.
- Real-time terminal visualization.
- Automated integration tests.
- Continuous integration on Linux and macOS.

## Getting Started

### Requirements

- GCC or Clang
- GNU Make
- POSIX-compatible operating system (Linux or macOS)

### Installation

Clone the repository:

```bash
git clone https://github.com/YassouSensai/elevator-simulation.git
cd elevator-simulation
```

Build the project:

```bash
make
```

### Usage

Run the simulation with five passengers:

```bash
./elevator-simulation 5
```

Alternatively, use the Makefile:

```bash
make run PASSENGERS=5
```

The number of passengers must be an integer between 1 and 1000.

### Example output

```text
=== Elevator simulation: 2 passengers ===

| 0      | 1      | 2      | 3      | 4      | State
| [EL  ] |        |        |        |        | <-- Waiting for requests
[PASSENGER 0] Request: 1 -> 3
|        | [EL  ] |        |        |        | <-- Picking up P0
|        | [EL  ] |        |        |        | <-- Opening doors
|        | [P0  ] |        |        |        | <-- Passenger entered; closing doors
[PASSENGER 1] Request: 2 -> 0
|        |        | [P0  ] |        |        | <-- Transporting P0 to floor 3
|        |        |        | [P0  ] |        | <-- Transporting P0 to floor 3
|        |        |        | [P0  ] |        | <-- Opening doors
|        |        |        | [EL  ] |        | <-- Passenger P0 arrived
```

`EL` represents an empty elevator, while `P0` represents
an elevator carrying passenger 0.

## Technical Architecture

The simulation is based on the producer-consumer design pattern.

```mermaid
flowchart LR
    P1[Passenger thread 0] --> B
    P2[Passenger thread 1] --> B
    PN[Passenger thread N] --> B
    B[Shared single-slot buffer] --> E[Elevator thread]
```

### Passenger threads — Producers

Each passenger is represented by an independent thread that:

1. Waits for a randomly generated arrival delay.
2. Requests transportation to a destination floor.
3. Waits until the elevator becomes available.
4. Submits its request through the shared buffer.

### Elevator thread — Consumer

The elevator runs in a dedicated thread that:

1. Waits for a passenger request.
2. Moves to the passenger's departure floor.
3. Picks up and transports the passenger.
4. Drops off the passenger at the requested destination.
5. Signals its availability for another request.

### Synchronization

| Primitive | Purpose |
|-----------|---------|
| `empty` semaphore | Indicates elevator availability |
| `full` semaphore | Signals a pending passenger request |
| `buffer_mutex` | Protects access to the shared buffer |
| `output_mutex` | Prevents overlapping terminal output |

The elevator processes only one passenger at a time.
The `empty` semaphore is released after the current trip
has been completed.

Named POSIX semaphores are used for compatibility with
both Linux and macOS.

### Thread termination

The main thread waits for all passenger threads using
`pthread_join()`.

It then sends a sentinel request to notify the elevator
thread that no more passengers are expected.

Once the elevator thread has terminated, synchronization
primitives and dynamically allocated memory are released.

## Project Structure

```text
elevator-simulation/
├── .github/
│   └── workflows/
│       └── ci.yml
├── src/
│   ├── main.c
│   ├── simulation.c
│   └── simulation.h
├── tests/
│   └── test_simulation.sh
├── doc/
├── .gitignore
├── Makefile
└── README.md
```

## Build and Development

| Command | Description |
|---------|-------------|
| `make` | Build the executable |
| `make run PASSENGERS=5` | Run the simulation |
| `make -j` | Build in parallel |
| `make test` | Run integration tests |
| `make clean` | Remove build artifacts |

The Makefile supports incremental compilation and automatic
header dependency tracking.

## Testing

Run the automated integration tests:

```bash
make test
```

The tests verify:

- Rejection of invalid command-line arguments.
- Successful simulation completion.
- Completion of exactly one trip per passenger.

GitHub Actions automatically builds and tests the project
on Linux and macOS.

## Limitations

- A single elevator with a capacity of one passenger.
- A fixed number of five floors.
- No guaranteed FIFO scheduling.
- No advanced elevator scheduling strategy.

## Author

Yassine Elkhalki

Computer Science and Information Systems Engineering Student.