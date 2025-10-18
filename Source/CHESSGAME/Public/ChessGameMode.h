// ChessGameMode.h
#pragma once

#include "CoreMinimal.h"
#include "ChessPiece.h"
#include "GameFramework/GameModeBase.h"
#include "ChessGameMode.generated.h"

UCLASS()
class CHESSGAME_API AChessGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AChessGameMode();

protected:
	virtual void BeginPlay() override;

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Chess")
	TSubclassOf<class AChessBoard> ChessBoardClass;

	UPROPERTY(BlueprintReadOnly, Category = "Chess")
	class AChessBoard* ChessBoardInstance;

	UFUNCTION(BlueprintCallable, Category = "Chess")
	void RestartGame();

	UFUNCTION(BlueprintCallable, Category = "Chess")
	void CheckGameState();

private:
	bool IsKingInCheck(EPieceColor KingColor);
	bool IsCheckmate(EPieceColor KingColor);
	bool IsStalemate(EPieceColor CurrentPlayer);
};