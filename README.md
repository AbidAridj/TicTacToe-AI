# TicTacToe-AI

An AI player for an N×N Tic-Tac-Toe game in which the goal is to align M symbols. The client is written in C, communicates with a game server over TCP, and uses Minimax with Alpha-Beta pruning.

*TP3 TPRO, 2CS, ESI. Based on the client and server provided by Hidouci & Hadim.*

## Features

- Heuristic evaluation of non-terminal board positions
- Minimax search with Alpha-Beta pruning
- Iterative deepening under the server's time limit (`TMO`)
- Configurable board size, alignment length and timeout

## Project Structure

| File | Description |
|---|---|
| `client.c` | AI player |
| `server.c` | Game server and referee |
| `test_estimation.c` | Tests for the evaluation function |

## Build and Run

Requires GCC on Linux or WSL.

```bash
gcc -Wall -Wextra -O2 client.c -o client
gcc server.c -o server
```

Run each command in a separate terminal:

```bash
./server [N M [TMO]]     # default: 7 4 5
./client [MAX_DEPTH]     # player X (connects first)
./client [MAX_DEPTH]     # player O
```

Each client asks for a player name, the server IP address (default `127.0.0.1`) and the port (default `12345`). `MAX_DEPTH` defaults to 20.

## How It Works

### Heuristic Evaluation

`estimation()` scans every window of length `M` in the four winning directions (horizontal, vertical and both diagonals).

- Empty windows and windows containing both X and O score zero.
- The weight of a window grows exponentially with the number of symbols it contains.
- An empty cell just before or after a window increases its weight.
- Positive scores favor X and negative scores favor O.
- The total is normalized to the open interval `(-1, 1)`, so it never equals a real win (`+1`) or loss (`-1`).

### Search

- X maximizes the score and O minimizes it.
- Alpha-Beta pruning skips branches that cannot change the decision.
- The search depth increases step by step (iterative deepening).
- The search stops 0.2 s before the timeout. Results from an unfinished depth are discarded.
- A forced win ends the search early. If a forced loss is detected, the move from the previous depth is kept.

## Contributions

| Member | Work |
|---|---|
| Member 1 | Heuristic evaluation function and its tests (branch `feature/estimation-function`) |
| Member 2 | Minimax review, time management, memory leak fix and client-server testing |

## Testing

The final client compiled with `-Wall -Wextra` without warnings. One complete game was played with the default settings (7×7, M = 4, 5 s), with the client playing against itself. X won, with no timeout or illegal move.

## Known Limitations

- Other board sizes and timeouts have not yet been tested.
- All empty cells are searched, without move ordering, which limits the depth on large boards.
- The server and client do not delimit incoming TCP messages. The losing client may therefore miss the end-of-game message.