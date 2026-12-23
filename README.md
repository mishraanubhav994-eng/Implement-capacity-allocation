# SWYNEX Task 03: Capacity Allocation

Simulated logistics project. Assigns shipments to vehicles without exceeding capacity and reports everything left unallocated. All data is fictional.

## Setup and run
C++17 compiler, make and bash.

    make        # build
    make run    # writes the three files in output/
    make test   # 5 validation cases

Without make:

    g++ -std=c++17 src/main.cpp -o allocator
    ./allocator data/practice-data.csv data/synthetic_vehicles.csv output

## Workflow
shipments CSV + vehicles CSV -> validate -> priority queue -> first-fit allocation -> `allocations.csv`, `unallocated.csv`, `vehicle_summary.csv`

## Changes from Task 2
The same validation and priority queue (high > medium > low, FIFO on ties) is kept. Added: vehicle fleet input, allocation, and the three reports.

## Key assumption: the fleet is synthetic
The supplied data has no vehicle IDs or fleet list, and every row's weight is within its own `vehicle_capacity`. Allocating row by row would leave nothing unallocated and no shared capacity to manage. So `data/synthetic_vehicles.csv` (made for this task) defines one vehicle of capacity 50 per zone. `vehicle_capacity` is used only as a per-row check (weight must not exceed it).

## Other assumptions
- A vehicle serves only its own zone.
- Shipments are not split.
- First fit: the first vehicle in file order with enough room is used.
- Weights and capacities are positive integers in the same (unspecified) unit.
- Invalid shipment rows are listed in `unallocated.csv` with the reason, never filled in.
- An invalid fleet file stops the run.
- Exit codes: 0 success (unallocated items are a normal result), 1 nothing produced, 2 some rows invalid.

## Result on practice data
16 allocated, 8 unallocated. Loads: A 48/50, B 45/50, C 49/50.

## Limitations
- Greedy by priority: it does not maximise total weight or item count.
- Simple CSV only (no quoted commas); no JSON input.
- No routing, time windows or volume limits.
- A failed run leaves earlier output files in place.

## Complexity
O(n log n + n*v) for n shipments and v vehicles.
