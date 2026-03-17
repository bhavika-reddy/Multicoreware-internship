"""Responsibilities: 
• store the board 
• print the board 
• check validity of a move 
• retrieve row/column/subgrid values"""
class sudoko_Board:
    def __init__(self,board):
        self.board=board
    def print_board(self,board):
        for i in board:
            print(" ".join(map(str, i)))
    
    @staticmethod
    def retrieve_row(board, r):
        """Retrieve values from a specific row."""
        return board[r]
    
    @staticmethod
    def retrieve_column(board, c):
        """Retrieve values from a specific column."""
        col = []
        for i in range(9):
            col.append(board[i][c])
        return col
    
    @staticmethod
    def retrieve_subgrid_values(board, r, c):
        """Retrieve values from the 3x3 subgrid containing position (r, c)."""
        subgrid = []
        start_row = r - (r % 3)
        start_column = c - (c % 3)
        for i in range(start_row, start_row + 3):
            row = []
            for j in range(start_column, start_column + 3):
                row.append(board[i][j])
            subgrid.append(row)
        return subgrid
    
    @staticmethod
    def is_valid(board, r, c, v):
        """Check if placing value v at position (r, c) is valid."""
        if board[r][c] != 0:
            return False
        if v in board[r]:
            return False
        for i in range(9):
            if board[i][c] == v:
                return False
            # Check subgrid validity using efficient formula
            # r-(r%3)+i//3 gets row within subgrid
            # c-(c%3)+i%3 gets column within subgrid
            if board[r - (r % 3) + i // 3][c - (c % 3) + i % 3] == v:
                return False
        return True
    @staticmethod
    def input_validity(board):
        #checking for each column if repeated elements are present and also if each input is valid
        for k in range(9):
            x=sudoko_Board.retrieve_column(board, k)
            s=set()
            for i in x:
                if i!=0 and (i in s):
                    return False
                else:
                    s.add(i)
        for i in range(0,9,3):
            x=sudoko_Board.retrieve_subgrid_values(board, i, i)
            s=set()
            for j in x:
                for k in j:
                    if k!=0 and (k in s):
                        return False
                    else:
                        s.add(k)
        return True