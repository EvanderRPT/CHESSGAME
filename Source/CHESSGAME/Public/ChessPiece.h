// ChessPiece.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ChessPiece.generated.h"

UENUM(BlueprintType)
enum class EPieceType : uint8
{
    Pawn,
    Rook,
    Knight,
    Bishop,
    Queen,
    King
};

UENUM(BlueprintType)
enum class EPieceColor : uint8
{
    White,
    Black
};

UCLASS()
class CHESSGAME_API AChessPiece : public AActor
{
    GENERATED_BODY()
    
public:    
    AChessPiece();

protected:
    virtual void BeginPlay() override;

public:    
    virtual void Tick(float DeltaTime) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UStaticMeshComponent* PieceMesh;



    UPROPERTY()
    UMaterialInterface* OriginalMaterial;
    
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    EPieceType PieceType;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
    EPieceColor PieceColor;

    UPROPERTY(BlueprintReadWrite, Category = "Chess")
    FIntPoint BoardPosition;

    UPROPERTY(BlueprintReadWrite, Category = "Chess")
    bool bHasMoved;

    UPROPERTY(BlueprintReadWrite, Category = "Chess")
    bool bIsSelected;

    // Check if move is valid for this piece type
    UFUNCTION(BlueprintCallable, Category = "Chess")
    virtual bool IsValidMove(FIntPoint From, FIntPoint To, class AChessBoard* Board);

    // Get all possible moves for this piece
    UFUNCTION(BlueprintCallable, Category = "Chess")
    virtual TArray<FIntPoint> GetPossibleMoves(class AChessBoard* Board);

    UFUNCTION(BlueprintCallable, Category = "Chess")
    void SetSelected(bool bSelected);

    UFUNCTION(BlueprintCallable, Category = "Chess")
    void MoveTo(FVector WorldLocation, FIntPoint NewBoardPos);

protected:
    // Helper function to check if path is clear (for rook, bishop, queen)
    bool IsPathClear(FIntPoint From, FIntPoint To, class AChessBoard* Board);

    UPROPERTY(EditAnywhere, Category = "Chess")
    UMaterialInterface* SelectedMaterial;

  
};