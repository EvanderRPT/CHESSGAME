from fastapi import FastAPI, Request
from fastapi.responses import JSONResponse
import uvicorn
import chess
import json
import torch
import re
import random
from transformers import pipeline

try:
    pipe = pipeline(
        "text-generation",
        model=r"F:\Dev\AI\Models\LLM\gemma",
        device="xpu",
        torch_dtype=torch.bfloat16
    )
    print("INFO: LLM pipeline initialized")
except Exception as init_err:
    print(f"WARNING: LLM pipeline not available: {init_err}")
    pipe = None

app = FastAPI()

PIECE_MAP = {
    "P": "p", "R": "r", "N": "n", "B": "b", "Q": "q", "K": "k",
}

def build_fen_from_pieces(pieces_data, turn):
    """Convert pieces list to FEN string using python-chess."""
    board = chess.Board(None)
    board.clear()

    for piece in pieces_data:
        ptype = piece["type"]
        color = piece["color"]
        row = piece["row"]
        col = piece["col"]
        
        rank = row
        file = col
        square = chess.square(file, rank)
        
        symbol = PIECE_MAP.get(ptype, "p")
        if color == "white":
            symbol = symbol.upper()
        
        board.set_piece_at(square, chess.Piece.from_symbol(symbol))
    
    board.turn = (turn == "white")
    full_fen = board.fen()
    
    return full_fen

def extract_uci_from_text(text, board):
    """Extract UCI move from LLM response, handling various formats."""
    # Try standard UCI format first (e.g., e2e4, e7e8q)
    uci_match = re.search(r'\b([a-h][1-8][a-h][1-8][qrbnQRBN]?)\b', text)
    if uci_match:
        uci = uci_match.group(1).lower()
        try:
            move = chess.Move.from_uci(uci)
            if move in board.legal_moves:
                return uci
        except:
            pass
    
    # Try to parse algebraic notation (e.g., Nf3, Bc4, O-O)
    try:
        # Remove common LLM additions
        clean_text = text.strip().split('\n')[0].strip()
        clean_text = re.sub(r'[\.!?\s]+$', '', clean_text)
        
        # Try to parse as SAN (Standard Algebraic Notation)
        move = board.parse_san(clean_text)
        if move in board.legal_moves:
            return move.uci()
    except:
        pass
    
    return None

def get_smart_fallback_move(board, avoid_recent=None):
    """Get a good fallback move, avoiding repetitions."""
    legal_moves = list(board.legal_moves)
    if not legal_moves:
        return None
    
    # Filter out king moves unless necessary
    non_king_moves = [m for m in legal_moves if board.piece_at(m.from_square).piece_type != chess.KING]
    candidate_moves = non_king_moves if non_king_moves else legal_moves
    
    # Avoid reversing recent moves
    if avoid_recent:
        filtered = [m for m in candidate_moves 
                   if not (m.to_square == avoid_recent.from_square and 
                          m.from_square == avoid_recent.to_square)]
        if filtered:
            candidate_moves = filtered
    
    # Prioritize captures, then random
    captures = [m for m in candidate_moves if board.is_capture(m)]
    if captures:
        return random.choice(captures).uci()
    
    return random.choice(candidate_moves).uci()

# Track last move to avoid repetition
last_move = None

def generate_move(full_fen, board):
    """Prompt LLM to generate a UCI move with robust fallback."""
    global last_move
    
    # Enhanced prompt that explicitly requests UCI format
    system_prompt = """You are a chess engine. You must respond ONLY with a valid UCI move notation.

UCI format examples:
- e2e4 (move from e2 to e4)
- g1f3 (knight from g1 to f3)
- e7e8q (pawn promotion to queen)

NO other text, NO explanations, NO algebraic notation like Nf3 or Bc4. ONLY UCI format."""

    user_prompt = f"""Position (FEN): {full_fen}

Your move (UCI format only):"""

    messages = [
        {"role": "system", "content": system_prompt},
        {"role": "user", "content": user_prompt},
    ]

    # Try LLM generation
    if pipe is not None:
        try:
            raw_output = pipe(messages, max_new_tokens=50, do_sample=True, temperature=0.7)
            
            if isinstance(raw_output, list) and raw_output:
                output = raw_output[0]
            else:
                output = raw_output
            
            if isinstance(output, dict) and 'generated_text' in output:
                generated_text = output['generated_text']
                # Extract assistant response
                if isinstance(generated_text, list) and len(generated_text) > 2:
                    response_text = generated_text[-1].get('content', '')
                else:
                    response_text = str(generated_text).split('assistant')[-1] if 'assistant' in str(generated_text) else str(generated_text)[-100:]
            else:
                response_text = str(output)[-100:]
            
            # Try to extract UCI
            uci = extract_uci_from_text(response_text, board)
            if uci:
                print(f"LLM move: {uci}")
                move = chess.Move.from_uci(uci)
                last_move = move
                return uci
            else:
                print(f"LLM response not valid UCI: {response_text[:50]}")
        
        except Exception as gen_err:
            print(f"LLM generation error: {gen_err}")
    
    # Smart fallback
    print("Using smart fallback move")
    uci = get_smart_fallback_move(board, last_move)
    if uci:
        last_move = chess.Move.from_uci(uci)
    return uci

def uci_to_coords(uci):
    """Convert UCI to row/col coordinates."""
    if len(uci) < 4:
        return None, None, None, None, ""
    
    from_file = ord(uci[0]) - ord('a')
    from_rank = int(uci[1])
    to_file = ord(uci[2]) - ord('a')
    to_rank = int(uci[3])
    
    from_row = from_rank - 1
    to_row = to_rank - 1
    from_col = from_file
    to_col = to_file
    
    promo = uci[4:] if len(uci) > 4 else ""
    promo_map = {"q": "q", "r": "r", "b": "b", "n": "n"}
    promo_type = promo_map.get(promo.lower(), "")
    
    return from_row, from_col, to_row, to_col, promo_type

@app.post("/move")
async def get_ai_move(request: Request):
    try:
        body = await request.json()
        pieces = body.get("pieces", [])
        turn = body.get("turn", "white")

        if turn != "black":
            return JSONResponse({"error": "AI only plays as black"}, status_code=400)

        full_fen = build_fen_from_pieces(pieces, turn)
        board = chess.Board(full_fen)
        
        print(f"Position FEN: {full_fen}")

        if board.is_game_over():
            return JSONResponse({"error": "Game over"}, status_code=400)

        uci = generate_move(full_fen, board)
        if not uci:
            return JSONResponse({"error": "No legal moves"}, status_code=500)

        from_row, from_col, to_row, to_col, promotion = uci_to_coords(uci)
        
        print(f"AI move: {uci} -> ({from_row},{from_col}) to ({to_row},{to_col}), promo: {promotion}")

        return JSONResponse({
            "from_row": from_row,
            "from_col": from_col,
            "to_row": to_row,
            "to_col": to_col,
            "promotion": promotion
        })

    except Exception as e:
        print(f"Endpoint error: {e}")
        import traceback
        traceback.print_exc()
        return JSONResponse({"error": str(e)}, status_code=500)

if __name__ == "__main__":
    uvicorn.run(app, host="127.0.0.1", port=8000)