// ChessGameMode.cpp
#include "ChessGameMode.h"
#include "ChessPlayerController.h"
#include "ChessBoard.h"
#include "ChessPiece.h"
#include "Kismet/GameplayStatics.h"

AChessGameMode::AChessGameMode()
{
    PlayerControllerClass = AChessPlayerController::StaticClass();
}

void AChessGameMode::BeginPlay()
{
    Super::BeginPlay();

    // Find or spawn chess board
    TArray<AActor*> FoundBoards;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AChessBoard::StaticClass(), FoundBoards);

    if (FoundBoards.Num() > 0)
    {
        ChessBoardInstance = Cast<AChessBoard>(FoundBoards[0]);
    }
    else if (ChessBoardClass)
    {
        FVector SpawnLocation = FVector::ZeroVector;
        FRotator SpawnRotation = FRotator::ZeroRotator;
        ChessBoardInstance = GetWorld()->SpawnActor<AChessBoard>(ChessBoardClass, SpawnLocation, SpawnRotation);
    }
}

void AChessGameMode::RestartGame()
{
    if (ChessBoardInstance)
    {
        // Destroy all pieces
        for (AChessPiece* Piece : ChessBoardInstance->AllPieces)
        {
            if (Piece)
            {
                Piece->Destroy();
            }
        }
        ChessBoardInstance->AllPieces.Empty();

        // Respawn pieces
        ChessBoardInstance->SpawnPieces();
    }

    // Reset player controller
    AChessPlayerController* PC = Cast<AChessPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
    if (PC)
    {
        PC->CurrentTurn = EPlayerTurn::White;
        PC->SelectedPiece = nullptr;
        if (ChessBoardInstance)
        {
            ChessBoardInstance->ClearHighlights();
        }
    }
}

void AChessGameMode::CheckGameState()
{
    if (!ChessBoardInstance) return;

    AChessPlayerController* PC = Cast<AChessPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0));
    if (!PC) return;

    EPieceColor CurrentColor = (PC->CurrentTurn == EPlayerTurn::White) ? EPieceColor::White : EPieceColor::Black;

    if (IsCheckmate(CurrentColor))
    {
        UE_LOG(LogTemp, Warning, TEXT("Checkmate! %s loses!"), 
            CurrentColor == EPieceColor::White ? TEXT("White") : TEXT("Black"));
    }
    else if (IsStalemate(CurrentColor))
    {
        UE_LOG(LogTemp, Warning, TEXT("Stalemate! Game is a draw!"));
    }
    else if (IsKingInCheck(CurrentColor))
    {
        UE_LOG(LogTemp, Warning, TEXT("%s is in check!"),
            CurrentColor == EPieceColor::White ? TEXT("White") : TEXT("Black"));
    }
}

bool AChessGameMode::IsKingInCheck(EPieceColor KingColor)
{
    if (!ChessBoardInstance) return false;

    // Find the king
    AChessPiece* King = nullptr;
    FIntPoint KingPos = UE::Math::TIntPoint<int32>();

    for (AChessPiece* Piece : ChessBoardInstance->AllPieces)
    {
        if (Piece && Piece->PieceType == EPieceType::King && Piece->PieceColor == KingColor)
        {
            King = Piece;
            KingPos = Piece->BoardPosition;
            break;
        }
    }

    if (!King) return false;

    // Check if any enemy piece can attack the king
    for (AChessPiece* Piece : ChessBoardInstance->AllPieces)
    {
        if (Piece && Piece->PieceColor != KingColor)
        {
            if (Piece->IsValidMove(Piece->BoardPosition, KingPos, ChessBoardInstance))
            {
                return true;
            }
        }
    }

    return false;
}

bool AChessGameMode::IsCheckmate(EPieceColor KingColor)
{
    if (!IsKingInCheck(KingColor)) return false;

    // Check if any move can get out of check
    for (AChessPiece* Piece : ChessBoardInstance->AllPieces)
    {
        if (Piece && Piece->PieceColor == KingColor)
        {
            TArray<FIntPoint> PossibleMoves = Piece->GetPossibleMoves(ChessBoardInstance);
            
            if (PossibleMoves.Num() > 0)
            {
                // Has at least one valid move, not checkmate
                return false;
            }
        }
    }

    return true;
}

bool AChessGameMode::IsStalemate(EPieceColor CurrentPlayer)
{
    if (IsKingInCheck(CurrentPlayer)) return false;

    // Check if current player has any valid moves
    for (AChessPiece* Piece : ChessBoardInstance->AllPieces)
    {
        if (Piece && Piece->PieceColor == CurrentPlayer)
        {
            TArray<FIntPoint> PossibleMoves = Piece->GetPossibleMoves(ChessBoardInstance);
            
            if (PossibleMoves.Num() > 0)
            {
                return false;
            }
        }
    }

    return true;
}