// ChessPlayerController.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "ChessPiece.h"
#include "ChessPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class AChessBoard;
class AChessPiece;

UENUM(BlueprintType)
enum class EPlayerTurn : uint8
{
    White,
    Black
};

UCLASS()
class CHESSGAME_API AChessPlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    AChessPlayerController();

protected:
    virtual void BeginPlay() override;
    virtual void SetupInputComponent() override;

public:
    virtual void Tick(float DeltaTime) override;

    // Enhanced Input
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputMappingContext* ChessInputMapping;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* ClickAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* MousePositionAction;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
    UInputAction* RotateCameraAction;

    // Camera settings
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float CameraRotationSpeed;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float CameraDistance;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float CameraHeight;

    // Game state
    UPROPERTY(BlueprintReadWrite, Category = "Chess")
    AChessBoard* ChessBoard;

    UPROPERTY(BlueprintReadWrite, Category = "Chess")
    AChessPiece* SelectedPiece;

    UPROPERTY(BlueprintReadWrite, Category = "Chess")
    EPlayerTurn CurrentTurn;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Chess")
    FVector2D CurrentMousePosition;

    // AI opponent configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    bool bEnableAIOpponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    EPieceColor AIOpponentColor;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    FString AIServerUrl;

    UFUNCTION(BlueprintCallable, Category = "AI")
    void RequestAIMove();

protected:
    // Input callbacks
    void OnClick(const FInputActionValue& Value);
    void OnMousePosition(const FInputActionValue& Value);
    void OnRotateCamera(const FInputActionValue& Value);

    // Helper functions
    void HandlePieceSelection(AChessPiece* ClickedPiece);
    void HandleBoardClick(FIntPoint BoardPosition);
    bool IsCorrectTurn(AChessPiece* Piece);
    void SwitchTurn();

    UFUNCTION(BlueprintCallable, Category = "Chess")
    void PerformRaycast();

private:
    float CameraYaw;
    
};