# Each must appear, in this order. The input ends during the last search, which must end it too.
set(expected
    "id name desperado"
    "uciok"
    "readyok"
    "info depth 3 score cp -?[0-9]+ nodes [0-9]+ nps [0-9]+ time [0-9]+ pv( [a-h][1-8][a-h][1-8])+"
    "bestmove [a-h][1-8][a-h][1-8]"
    "info string Illegal move: e2e4"
    "info string Invalid position"
    "score mate 1 [^\n]* pv a1a8"
    "bestmove a1a8"
    "score mate -[0-9]+ "
    "bestmove g8[f-h]8"
    "bestmove 0000"
    "readyok"
    "bestmove [a-h][1-8][a-h][1-8]"
    "bestmove [a-h][1-8][a-h][1-8]"
    "bestmove [a-h][1-8][a-h][1-8]"
)
