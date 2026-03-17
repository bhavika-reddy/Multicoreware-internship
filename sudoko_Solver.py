"""Responsibilities: 
• implement solving algorithm 
• fill empty cells using backtracking algorithm
• check solution validity"""
from sudoko_Board import *
class sudoko_Solver:
    def __init__(self,board):
        self.board=board
    def empty_spaces(self,board):
        for i in range(9):
            for j in range(9):
                if board[i][j]==0:
                    return (i,j)
        return None
    def solve(self,board):
        empty = self.empty_spaces(board)
        if not empty:
            return True  # Puzzle solved
        
        r, c = empty
        
        # Try values 1-9
        for v in range(1, 10):
            if sudoko_Board.is_valid(board, r, c, v):
                board[r][c] = v
                
                if self.solve(board):
                    return True
                
                # Backtrack
                board[r][c] = 0
        
        return False
    
    @staticmethod
    def check_validity(board):
        """Check if solved board is valid.
        
        Args:
            board: The solved Sudoku board
            
        Returns:
            bool: True if solution is valid, False otherwise
        """
        # Check rows
        for i in board:
            if sum(i)!=45:
                return False
        
        # Check columns
        for i in range(9):
            x = sum(sudoko_Board.retrieve_column(board, i))
            if x != 45:
                return False
        
        # Check subgrids
        for i in range(0, 9, 3):
            x = sudoko_Board.retrieve_subgrid_values(board, i, i)
            s = 0
            for j in x:
                s = s + sum(j)
            if s != 45:
                return False
        
        return True
            