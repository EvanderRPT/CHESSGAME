// ChessBoard.cpp
#include "ChessBoard.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "ChessGameMode.h"

AChessBoard::AChessBoard()
{
    PrimaryActorTick.bCanEverTick = false;

    BoardRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BoardRoot"));
    RootComponent = BoardRoot;

    TileSize = 100.0f;
 
    // Initialize board array
    for (int32 x = 0; x < 8; x++)
    {
        for (int32 y = 0; y < 8; y++)
        {
            Board[x][y] = TArray<AChessPiece*>();
        }
    }
  
 
}

void AChessBoard::BeginPlay()
{
    Super::BeginPlay();
    
    InitializeBoard();
    SpawnPieces();
}

void AChessBoard::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AChessBoard::InitializeBoard()
{
    if (!TileMesh) return;

    TileComponents.Empty();
    OriginalTileMaterials.Empty();

    for (int32 x = 0; x < 8; x++)
    {
        for (int32 y = 0; y < 8; y++)
        {
            FString TileName = FString::Printf(TEXT("Tile_%d_%d"), x, y);
            UStaticMeshComponent* TileComp = NewObject<UStaticMeshComponent>(this, *TileName);
            
            if (TileComp)
            {
                TileComp->SetupAttachment(RootComponent);
                TileComp->SetStaticMesh(TileMesh);
                TileComp->RegisterComponent();

                FVector Location = FVector(x * TileSize, y * TileSize, 0.0f);
                TileComp->SetRelativeLocation(Location);

                // Checkerboard pattern
                bool bIsWhite = (x + y) % 2 == 0;
                UMaterialInterface* TileMat = bIsWhite ? WhiteTileMaterial : BlackTileMaterial;
                
                if (TileMat)
                {
                    TileComp->SetMaterial(0, TileMat);
                    OriginalTileMaterials.Add(TileMat);
                }

                TileComponents.Add(TileComp);
            }
        }
    }
}

void AChessBoard::SpawnPieces()
{
    // White pieces
    SpawnPiece(RookClass, EPieceType::Rook, EPieceColor::White, 0, 0);
    SpawnPiece(KnightClass, EPieceType::Knight, EPieceColor::White, 0, 1);
    SpawnPiece(BishopClass, EPieceType::Bishop, EPieceColor::White, 0, 2);
    SpawnPiece(QueenClass, EPieceType::Queen, EPieceColor::White, 0, 3);
    SpawnPiece(KingClass, EPieceType::King, EPieceColor::White, 0, 4);
    SpawnPiece(BishopClass, EPieceType::Bishop, EPieceColor::White, 0, 5);
    SpawnPiece(KnightClass, EPieceType::Knight, EPieceColor::White, 0, 6);
    SpawnPiece(RookClass, EPieceType::Rook, EPieceColor::White, 0, 7);

    for (int32 i = 0; i < 8; i++)
    {
        SpawnPiece(PawnClass, EPieceType::Pawn, EPieceColor::White, 1, i);
    }

    // Black pieces
    SpawnPiece(RookClass, EPieceType::Rook, EPieceColor::Black, 7, 0);
    SpawnPiece(KnightClass, EPieceType::Knight, EPieceColor::Black, 7, 1);
    SpawnPiece(BishopClass, EPieceType::Bishop, EPieceColor::Black, 7, 2);
    SpawnPiece(QueenClass, EPieceType::Queen, EPieceColor::Black, 7, 3);
    SpawnPiece(KingClass, EPieceType::King, EPieceColor::Black, 7, 4);
    SpawnPiece(BishopClass, EPieceType::Bishop, EPieceColor::Black, 7, 5);
    SpawnPiece(KnightClass, EPieceType::Knight, EPieceColor::Black, 7, 6);
    SpawnPiece(RookClass, EPieceType::Rook, EPieceColor::Black, 7, 7);

    for (int32 i = 0; i < 8; i++)
    {
        SpawnPiece(PawnClass, EPieceType::Pawn, EPieceColor::Black, 6, i);
    }
}

void AChessBoard::SpawnPiece(TSubclassOf<AChessPiece> PieceClass, EPieceType Type, EPieceColor Color, int32 Row, int32 Col)
{
    if (!PieceClass) return;

    FVector SpawnLocation = GetWorldLocationFromBoard(FIntPoint(Row, Col));
    SpawnLocation.Z += 50.0f; // Offset above board

    FActorSpawnParameters SpawnParams;
    SpawnParams.Owner = this;

    AChessPiece* Piece = GetWorld()->SpawnActor<AChessPiece>(PieceClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
    
    if (Piece)
    {
        Piece->PieceType = Type;
        Piece->PieceColor = Color;
        if (Color == EPieceColor::White)
        {
            Piece->OriginalMaterial = WhitePieceMaterial;
        }
        else if (Color == EPieceColor::Black)
        {
            Piece->OriginalMaterial = BlackPieceMaterial;
        }
        int PieceValue = GetPieceValue(Piece->PieceType);
        int SignedValue = (Color == EPieceColor::Black) ? PieceValue : -PieceValue;
        
        Piece->BoardPosition = FIntPoint(Row, Col);
        Board[Row][Col].Add(Piece);
        AllPieces.Add(Piece);
    }
}

int AChessBoard::GetPieceValue(EPieceType PieceType)
{
    switch (PieceType)
    {
    case EPieceType::Pawn:   return 1;
    case EPieceType::Rook:   return 5;
    case EPieceType::Knight: return 5;
    case EPieceType::Bishop: return 5;
    case EPieceType::Queen:  return 100;
    case EPieceType::King:   return 10000;
    default: return 0;
    }
    
}

AChessPiece* AChessBoard::GetPieceAt(FIntPoint Position) const
{
    if (Position.X >= 0 && Position.X < 8 && Position.Y >= 0 && Position.Y < 8)
    {
        if (Board[Position.X][Position.Y].Num() > 0)
        {
            return Board[Position.X][Position.Y][0];
        }
    }
    return nullptr;
}

FVector AChessBoard::GetWorldLocationFromBoard(FIntPoint Position) const
{
    FVector RelativeLocation = FVector(Position.X * TileSize, Position.Y * TileSize, 0.0f);
    return GetActorLocation() + GetActorRotation().RotateVector(RelativeLocation);
}

FIntPoint AChessBoard::GetBoardPositionFromWorld(FVector WorldLocation) const
{
    FVector LocalLocation = GetActorRotation().UnrotateVector(WorldLocation - GetActorLocation());
    
    int32 X = FMath::RoundToInt(LocalLocation.X / TileSize);
    int32 Y = FMath::RoundToInt(LocalLocation.Y / TileSize);
    
    return FIntPoint(X, Y);
}

void AChessBoard::HighlightTiles(const TArray<FIntPoint>& Positions)
{
    ClearHighlights();

    if (!HighlightMaterial) return;

    for (const FIntPoint& Pos : Positions)
    {
        if (Pos.X >= 0 && Pos.X < 8 && Pos.Y >= 0 && Pos.Y < 8)
        {
            int32 Index = Pos.X * 8 + Pos.Y;
            if (TileComponents.IsValidIndex(Index))
            {
                TileComponents[Index]->SetMaterial(0, HighlightMaterial);
            }
        }
    }
}

void AChessBoard::ClearHighlights()
{
    for (int32 i = 0; i < TileComponents.Num(); i++)
    {
        if (TileComponents.IsValidIndex(i) && OriginalTileMaterials.IsValidIndex(i))
        {
            TileComponents[i]->SetMaterial(0, OriginalTileMaterials[i]);
        }
    }
}
bool AChessBoard::MovePiece(FIntPoint From, FIntPoint To, EPieceType PromotionType /*= EPieceType::Pawn*/)
{
    AChessPiece* Piece = GetPieceAt(From);
    if (!Piece) return false;

    if (!Piece->IsValidMove(From, To, this))
        return false;

    EPieceColor PieceColor = Piece->PieceColor;  // Save for promotion

    // Capture piece at destination
    AChessPiece* TargetPiece = GetPieceAt(To);
    if (TargetPiece)
    {
        const bool bCapturedKing = (TargetPiece->PieceType == EPieceType::King);

        AllPieces.Remove(TargetPiece);
        Board[To.X][To.Y].Remove(TargetPiece);
        TargetPiece->Destroy();

        if (bCapturedKing)
        {
            // King captured: trigger Game Over and restart a new game
            if (UWorld* World = GetWorld())
            {
                if (AChessGameMode* GM = Cast<AChessGameMode>(UGameplayStatics::GetGameMode(World)))
                {
                    GM->RestartGame();
                }
            }
            // Do not continue moving after restart
            return true;
        }
    }

    // Move piece
    Board[From.X][From.Y].Remove(Piece);
    Board[To.X][To.Y].Add(Piece);
    
    FVector NewLocation = GetWorldLocationFromBoard(To);
    NewLocation.Z += 50.0f;
    Piece->MoveTo(NewLocation, To);

    // Handle promotion if specified (Pawn means "none")
    if (PromotionType != EPieceType::Pawn)
    {
        // Verify it's a valid promotion scenario (pawn to end rank)
        int32 PromotionRow = (PieceColor == EPieceColor::White) ? 7 : 0;
        if (Piece->PieceType != EPieceType::Pawn || To.X != PromotionRow)
        {
            UE_LOG(LogTemp, Warning, TEXT("Invalid promotion attempt"));
            return false;
        }

        // Determine new class based on promotion type
        TSubclassOf<AChessPiece> NewClass;
        switch (PromotionType)
        {
            case EPieceType::Rook:   NewClass = RookClass; break;
            case EPieceType::Knight: NewClass = KnightClass; break;
            case EPieceType::Bishop: NewClass = BishopClass; break;
            case EPieceType::Queen:  NewClass = QueenClass; break;
            default:
                UE_LOG(LogTemp, Warning, TEXT("Unknown promotion type"));
                return false;
        }

        // Remove old pawn
        Board[To.X][To.Y].Remove(Piece);
        AllPieces.Remove(Piece);
        Piece->Destroy();

        // Spawn promoted piece
        FVector Loc = GetWorldLocationFromBoard(To);
        Loc.Z += 50.0f;
        FActorSpawnParameters SpawnParams;
        SpawnParams.Owner = this;

        AChessPiece* NewPiece = GetWorld()->SpawnActor<AChessPiece>(NewClass, Loc, FRotator::ZeroRotator, SpawnParams);
        if (NewPiece)
        {
            NewPiece->PieceType = PromotionType;
            NewPiece->PieceColor = PieceColor;
            NewPiece->BoardPosition = To;
            NewPiece->bHasMoved = true;
            
            Board[To.X][To.Y].Add(NewPiece);
            AllPieces.Add(NewPiece);
            UE_LOG(LogTemp, Log, TEXT("Promoted pawn to %s"), *UEnum::GetValueAsString(PromotionType));
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to spawn promoted piece"));
            return false;
        }
    }

    return true;
}