# TicTacToe-AI
## Development Progress

### Member 1 – Heuristic Evaluation Function

**Branch:** `feature/estimation-function`

Implemented the heuristic evaluation function (`estimation()`) in `client.c`, replacing the original random evaluation.

The implementation includes:
- Evaluating all possible windows of length `M` in the four winning directions: horizontal, vertical, and both diagonals.
- Counting consecutive X and O symbols in each window.
- Assigning higher weights to windows containing more consecutive symbols.
- Ignoring windows containing both X and O.
- Giving additional weight to open-ended windows.
- Using an X-centric evaluation: positive scores favor X, while negative scores favor O.
- Normalizing the final score to keep it within the range `[-1, 1]`.

Added `test_estimation.c` to test the evaluation function against basic board configurations.

**Status:** Implemented and tested.

### Remaining Work – Minimax / Time Management

The next development tasks are:

- Review and test the Minimax with Alpha-Beta Pruning behavior.
- Implement or complete the search time limitation using the server-provided `TMO` value.
- Ensure the AI stops searching within the allowed time and returns the best move found so far.
- Test the complete client-server game with different search depths and time limits.

**Note:** The heuristic evaluation function is X-centric, so Minimax should maximize the score for X and minimize it for O.
