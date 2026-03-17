from sudoko_Solver import *
from sudoko_Board import *
"""Responsibilities: 
• load puzzle 
• call solver 
• display results"""
class sudoko_Game:
    def __init__(self,board):
        self.board=board
    def display(self,board):
        if sudoko_Solver.check_validity(board):
            for i in board:
                print(" ".join(map(str, i)))
        else:
            print("Invalid solution")
    
    @staticmethod
    def validate_input_row(row):
        #checking if each input is valid and also if repeated elements are present in the row
        s = set()
        for i in row:
            if i>9 or i<0:
                return False
            if i!=0 and (i in s):
                return False
            else:
                s.add(i)
        return True
    
            
        
                
                