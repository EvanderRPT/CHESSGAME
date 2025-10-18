// ChessPiece.cpp
#include "ChessPiece.h"
#include "ChessBoard.h"
#include "Materials/MaterialInterface.h"

AChessPiece::AChessPiece()
{
    PrimaryActorTick.bCanEverTick = true;

    PieceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PieceMesh"));
    RootComponent = PieceMesh;

    bHasMoved = false;
    bIsSelected = false;
}

void AChessPiece::BeginPlay()
{
    Super::BeginPlay();
    
    // if (PieceMesh && PieceMesh->GetMaterial(0))
    // {
    //     OriginalMaterial = PieceMesh->GetMaterial(0);
    // }
    FTimerHandle TimerHandle;
   GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]()
   {
       if (PieceMesh && OriginalMaterial)
       {
           PieceMesh->SetMaterial(0, OriginalMaterial);
       }
   }, 1.f, false);
}

void AChessPiece::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AChessPiece::SetSelected(bool bSelected)
{
    bIsSelected = bSelected;
    
    if (PieceMesh)
    {
        if (bSelected && SelectedMaterial)
        {
            PieceMesh->SetMaterial(0, SelectedMaterial);
        }
        else if (OriginalMaterial)
        {
            PieceMesh->SetMaterial(0, OriginalMaterial);
        }
    }
}

void AChessPiece::MoveTo(FVector WorldLocation, FIntPoint NewBoardPos)
{
    SetActorLocation(WorldLocation);
    BoardPosition = NewBoardPos;
    bHasMoved = true;
}

bool AChessPiece::IsPathClear(FIntPoint From, FIntPoint To, AChessBoard* Board)
{
    if (!Board) return false;

    int32 DirX = FMath::Sign(To.X - From.X);
    int32 DirY = FMath::Sign(To.Y - From.Y);
    
    FIntPoint Current = From;
    Current.X += DirX;
    Current.Y += DirY;

    while (Current != To)
    {
        if (Board->GetPieceAt(Current))
        {
            return false;
        }
        Current.X += DirX;
        Current.Y += DirY;
    }

    return true;
}

bool AChessPiece::IsValidMove(FIntPoint From, FIntPoint To, AChessBoard* Board)
{
    if (!Board) return false;

    // Check bounds
    if (To.X < 0 || To.X >= 8 || To.Y < 0 || To.Y >= 8)
        return false;

    // Can't capture own piece
    AChessPiece* TargetPiece = Board->GetPieceAt(To);
    if (TargetPiece && TargetPiece->PieceColor == PieceColor)
        return false;

    int32 DeltaX = To.X - From.X;
    int32 DeltaY = To.Y - From.Y;

    switch (PieceType)
    {
        case EPieceType::Pawn:
        {
            int32 Direction = (PieceColor == EPieceColor::White) ? 1 : -1;
            
            // Move forward
            if (DeltaX == Direction && DeltaY == 0 && !TargetPiece)
                return true;
            
            // Initial two square move
            if (DeltaX == Direction * 2 && DeltaY == 0 && !bHasMoved && !TargetPiece)
            {
                FIntPoint Between(From.X + Direction, From.Y);
                return !Board->GetPieceAt(Between);
            }
            
            // Capture diagonally
            if (DeltaX == Direction && FMath::Abs(DeltaY) == 1 && TargetPiece)
                return true;
                
            return false;
        }

        case EPieceType::Rook:
        {
            if (DeltaX == 0 || DeltaY == 0)
                return IsPathClear(From, To, Board);
            return false;
        }

        case EPieceType::Knight:
        {
            int32 AbsX = FMath::Abs(DeltaX);
            int32 AbsY = FMath::Abs(DeltaY);
            return (AbsX == 2 && AbsY == 1) || (AbsX == 1 && AbsY == 2);
        }

        case EPieceType::Bishop:
        {
            if (FMath::Abs(DeltaX) == FMath::Abs(DeltaY))
                return IsPathClear(From, To, Board);
            return false;
        }

        case EPieceType::Queen:
        {
            if (DeltaX == 0 || DeltaY == 0 || FMath::Abs(DeltaX) == FMath::Abs(DeltaY))
                return IsPathClear(From, To, Board);
            return false;
        }

        case EPieceType::King:
        {
            return FMath::Abs(DeltaX) <= 1 && FMath::Abs(DeltaY) <= 1;
        }
    }

    return false;
}

TArray<FIntPoint> AChessPiece::GetPossibleMoves(AChessBoard* Board)
{
    TArray<FIntPoint> Moves;
    
    for (int32 x = 0; x < 8; x++)
    {
        for (int32 y = 0; y < 8; y++)
        {
            FIntPoint Target(x, y);
            if (IsValidMove(BoardPosition, Target, Board))
            {
                Moves.Add(Target);
            }
        }
    }
    
    return Moves;
}