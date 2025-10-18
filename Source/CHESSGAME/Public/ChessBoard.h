// ChessBoard.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChessPiece.h"
#include "ChessBoard.generated.h"

UCLASS()
class CHESSGAME_API AChessBoard : public AActor
{
    GENERATED_BODY()
    
public:    
    AChessBoard();

protected:
    virtual void BeginPlay() override;

public:    
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USceneComponent* BoardRoot;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    float TileSize;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    UStaticMesh* TileMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    UMaterialInterface* WhiteTileMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    UMaterialInterface* BlackTileMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    UMaterialInterface* WhitePieceMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    UMaterialInterface* BlackPieceMaterial;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    UMaterialInterface* HighlightMaterial;

    // Piece class references
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess|Pieces")
    TSubclassOf<AChessPiece> PawnClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess|Pieces")
    TSubclassOf<AChessPiece> RookClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess|Pieces")
    TSubclassOf<AChessPiece> KnightClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess|Pieces")
    TSubclassOf<AChessPiece> BishopClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess|Pieces")
    TSubclassOf<AChessPiece> QueenClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess|Pieces")
    TSubclassOf<AChessPiece> KingClass;

    // Board state
    UPROPERTY()
    TArray<UStaticMeshComponent*> TileComponents;

    UPROPERTY()
    TArray<AChessPiece*> AllPieces;

    UPROPERTY()
    TArray<UMaterialInterface*> OriginalTileMaterials;

    // Game functions
    UFUNCTION(BlueprintCallable, Category = "Chess")
    void InitializeBoard();

    UFUNCTION(BlueprintCallable, Category = "Chess")
    void SpawnPieces();

    UFUNCTION(BlueprintCallable, Category = "Chess")
    AChessPiece* GetPieceAt(FIntPoint Position) const;

    UFUNCTION(BlueprintCallable, Category = "Chess")
    FVector GetWorldLocationFromBoard(FIntPoint Position) const;

    UFUNCTION(BlueprintCallable, Category = "Chess")
    FIntPoint GetBoardPositionFromWorld(FVector WorldLocation) const;

    UFUNCTION(BlueprintCallable, Category = "Chess")
    void HighlightTiles(const TArray<FIntPoint>& Positions);

    UFUNCTION(BlueprintCallable, Category = "Chess")
    void ClearHighlights();
    
    // In AChessBoard class, update the UFUNCTION:
    UFUNCTION(BlueprintCallable, Category = "Chess")
    bool MovePiece(FIntPoint From, FIntPoint To, EPieceType PromotionType = EPieceType::Pawn);
    

private:
    void SpawnPiece(TSubclassOf<AChessPiece> PieceClass, EPieceType Type, EPieceColor Color, int32 Row, int32 Col);
    int GetPieceValue(EPieceType PieceType);
    
    TArray<AChessPiece*> Board[8][8];
};