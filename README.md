# Sudoku Solver

A Python-based Sudoku solver using Object-Oriented principles. 
This is a automatic 9×9 Sudoku puzzle solver uses backtracking algorithm.

## How to Run

1. Open a terminal in the project directory
2. Run the program:
   ```bash
   python main.py
   ```
3. Enter a 9×9 Sudoku puzzle row by row (use `0` for empty cells)
4. The program will validate and solve the puzzle

## Input Format

Enter 9 rows of numbers, each with 9 digits separated by spaces. Use `0` for empty cells.

## Project Structure

- **main.py** - Entry point that handles user input and program flow
- **sudoko_Board.py** - Manages the board, validates moves, and retrieves row/column/subgrid values
- **sudoko_Solver.py** - Implements the backtracking algorithm to solve the puzzle
- **sudoko_Game.py** - Controls puzzle loading, solving, and result display

## Requirements

- Python 3.x

## Example Input and Output:
- present in example.png please refer.


   ```markdown
   ![Solver Output](output.png)
   ```


