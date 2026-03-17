from sudoko_Game import *
from sudoko_Board import *
from sudoko_Solver import *
if __name__=="__main__":
    board=[]
    for i in range(9):
        print(f"enter row {i+1} values:")
        row=list(map(int,input().split()))
        if len(row)!=9:
            print("invalid input enter 9 numbers")
            exit()
        if not sudoko_Game.validate_input_row(row):
            print("input not valid check and try again")
            exit()
        board.append(row)
        
    if not sudoko_Board.input_validity(board):
        print("Invalid input check and try again")
        exit()
    else:
        game=sudoko_Game(board)
        board_obj=sudoko_Board(board)
        solver=sudoko_Solver(board)
        print("Initial board:")
        board_obj.print_board(board)
        
    if solver.solve(board):
        print("Solved board:")
        game.display(board)
    else:
        print("No solution exists")