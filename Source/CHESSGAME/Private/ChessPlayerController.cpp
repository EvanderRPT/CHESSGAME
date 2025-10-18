// ChessPlayerController.cpp
#include "ChessPlayerController.h"
#include "ChessBoard.h"
#include "ChessPiece.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonWriter.h"
#include "ChessGameMode.h"  // For CheckGameState
#include "Serialization/JsonSerializer.h"

AChessPlayerController::AChessPlayerController()
{
    PrimaryActorTick.bCanEverTick = true;
    bShowMouseCursor = true;
    bEnableClickEvents = true;
    bEnableMouseOverEvents = true;

    CameraRotationSpeed = 100.0f;
    CameraDistance = 1500.0f;
    CameraHeight = 1200.0f;
    CameraYaw = 0.0f;

    CurrentTurn = EPlayerTurn::White;
    SelectedPiece = nullptr;

    // AI defaults
    bEnableAIOpponent = true;
    AIOpponentColor = EPieceColor::Black;
    AIServerUrl = TEXT("http://127.0.0.1:8000/move");
}

void AChessPlayerController::BeginPlay()
{
    Super::BeginPlay();

    // Setup Enhanced Input
    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
    {
        if (ChessInputMapping)
        {
            Subsystem->AddMappingContext(ChessInputMapping, 0);
        }
    }

    // Find chess board in level
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), AChessBoard::StaticClass(), FoundActors);
    
    if (FoundActors.Num() > 0)
    {
        ChessBoard = Cast<AChessBoard>(FoundActors[0]);
    }

    // Position camera
    if (ChessBoard)
    {
        FVector BoardCenter = ChessBoard->GetActorLocation() + FVector(350.0f, 350.0f, 0.0f);
        FVector CameraLocation = BoardCenter + FVector(-CameraDistance, 0.0f, CameraHeight);
        FRotator CameraRotation = (BoardCenter - CameraLocation).Rotation();
        
        SetViewTarget(this);
        SetControlRotation(CameraRotation);
    }
}

void AChessPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
    {
        if (ClickAction)
        {
            EnhancedInput->BindAction(ClickAction, ETriggerEvent::Started, this, &AChessPlayerController::OnClick);
        }

        if (MousePositionAction)
        {
            EnhancedInput->BindAction(MousePositionAction, ETriggerEvent::Triggered, this, &AChessPlayerController::OnMousePosition);
        }

        if (RotateCameraAction)
        {
            EnhancedInput->BindAction(RotateCameraAction, ETriggerEvent::Triggered, this, &AChessPlayerController::OnRotateCamera);
        }
    }
}

void AChessPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void AChessPlayerController::OnClick(const FInputActionValue& Value)
{
    PerformRaycast();
}

void AChessPlayerController::OnMousePosition(const FInputActionValue& Value)
{
    FVector2D MousePosition = Value.Get<FVector2D>();
    CurrentMousePosition = MousePosition;
}

void AChessPlayerController::OnRotateCamera(const FInputActionValue& Value)
{
    if (!ChessBoard) return;

    float AxisValue = Value.Get<float>();
    CameraYaw += AxisValue * CameraRotationSpeed * GetWorld()->GetDeltaSeconds();

    FVector BoardCenter = ChessBoard->GetActorLocation() + FVector(350.0f, 350.0f, 0.0f);
    
    FRotator Rotation(0.0f, CameraYaw, 0.0f);
    FVector Offset = Rotation.RotateVector(FVector(-CameraDistance, 0.0f, 0.0f));
    Offset.Z = CameraHeight;
    
    FVector CameraLocation = BoardCenter + Offset;
    FRotator CameraRotation = (BoardCenter - CameraLocation).Rotation();
    
    SetControlRotation(CameraRotation);
}

void AChessPlayerController::PerformRaycast()
{
    FHitResult HitResult;
    bool bHit = GetHitResultUnderCursor(ECC_Visibility, false, HitResult);

    if (bHit)
    {
        // Check if we hit a chess piece
        AChessPiece* ClickedPiece = Cast<AChessPiece>(HitResult.GetActor());
        
        if (ClickedPiece)
        {
            HandlePieceSelection(ClickedPiece);
        }
        else if (ChessBoard)
        {
            // Clicked on board
            FIntPoint BoardPos = ChessBoard->GetBoardPositionFromWorld(HitResult.Location);
            HandleBoardClick(BoardPos);
        }
    }
}

void AChessPlayerController::HandlePieceSelection(AChessPiece* ClickedPiece)
{
    if (!ClickedPiece || !ChessBoard) return;

    // If we already have a piece selected, try to move to this piece's location (capture)
    if (SelectedPiece)
    {
        if (ClickedPiece == SelectedPiece)
        {
            // Deselect
            SelectedPiece->SetSelected(false);
            SelectedPiece = nullptr;
            ChessBoard->ClearHighlights();
        }
        else if (ClickedPiece->PieceColor != SelectedPiece->PieceColor)
        {
            // Try to capture
            HandleBoardClick(ClickedPiece->BoardPosition);
        }
        else
        {
            // Select different piece of same color
            SelectedPiece->SetSelected(false);
            SelectedPiece = ClickedPiece;
            
            if (IsCorrectTurn(SelectedPiece))
            {
                SelectedPiece->SetSelected(true);
                TArray<FIntPoint> ValidMoves = SelectedPiece->GetPossibleMoves(ChessBoard);
                ChessBoard->HighlightTiles(ValidMoves);
            }
            else
            {
                SelectedPiece = nullptr;
            }
        }
    }
    else
    {
        // Select new piece
        if (IsCorrectTurn(ClickedPiece))
        {
            SelectedPiece = ClickedPiece;
            SelectedPiece->SetSelected(true);
            TArray<FIntPoint> ValidMoves = SelectedPiece->GetPossibleMoves(ChessBoard);
            ChessBoard->HighlightTiles(ValidMoves);
        }
    }
}
void AChessPlayerController::HandleBoardClick(FIntPoint BoardPosition)
{
    if (!SelectedPiece || !ChessBoard) return;

    // Try to move the selected piece
    FIntPoint FromPos = SelectedPiece->BoardPosition;
    
    // Check for promotion
    bool bNeedsPromotion = (SelectedPiece->PieceType == EPieceType::Pawn) &&
        ((SelectedPiece->PieceColor == EPieceColor::White && BoardPosition.X == 7) ||
         (SelectedPiece->PieceColor == EPieceColor::Black && BoardPosition.X == 0));
    EPieceType PromoType = bNeedsPromotion ? EPieceType::Queen : EPieceType::Pawn;
    
    if (ChessBoard->MovePiece(FromPos, BoardPosition, PromoType))
    {
        SelectedPiece->SetSelected(false);
        SelectedPiece = nullptr;
        ChessBoard->ClearHighlights();
        SwitchTurn();
    }
}

bool AChessPlayerController::IsCorrectTurn(AChessPiece* Piece)
{
    if (!Piece) return false;

    if (CurrentTurn == EPlayerTurn::White && Piece->PieceColor == EPieceColor::White)
        return true;
    
    if (CurrentTurn == EPlayerTurn::Black && Piece->PieceColor == EPieceColor::Black)
        return true;

    return false;
}
void AChessPlayerController::SwitchTurn()
{
    CurrentTurn = (CurrentTurn == EPlayerTurn::White) ? EPlayerTurn::Black : EPlayerTurn::White;

    if (bEnableAIOpponent)
    {
        EPieceColor TurnColor = (CurrentTurn == EPlayerTurn::White) ? EPieceColor::White : EPieceColor::Black;
        if (TurnColor == AIOpponentColor)
        {
            // Clear any selection/highlights before AI acts
            if (SelectedPiece)
            {
                SelectedPiece->SetSelected(false);
                SelectedPiece = nullptr;
            }
            if (ChessBoard)
            {
                ChessBoard->ClearHighlights();
            }

            RequestAIMove();
        }
    }

    // Check game state after turn switch
    if (AChessGameMode* GM = Cast<AChessGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
    {
        GM->CheckGameState();
    }
}
// AI request: send current board to local server and apply returned move
void AChessPlayerController::RequestAIMove()
{
    if (!bEnableAIOpponent || !ChessBoard)
    {
        return;
    }

    // Build JSON payload: { pieces: [{type, color, row, col},...], turn: "white"/"black" }
    TSharedPtr<FJsonObject> Root = MakeShared<FJsonObject>();
    TArray<TSharedPtr<FJsonValue>> PiecesArray;

    for (AChessPiece* Piece : ChessBoard->AllPieces)
    {
        if (!Piece) continue;

        // Map EPieceType -> single-letter
        FString TypeStr;
        switch (Piece->PieceType)
        {
            case EPieceType::Pawn:  TypeStr = TEXT("P"); break;
            case EPieceType::Rook:  TypeStr = TEXT("R"); break;
            case EPieceType::Knight:TypeStr = TEXT("N"); break;
            case EPieceType::Bishop:TypeStr = TEXT("B"); break;
            case EPieceType::Queen: TypeStr = TEXT("Q"); break;
            case EPieceType::King:  TypeStr = TEXT("K"); break;
            default: TypeStr = TEXT("P"); break;
        }

        const FString ColorStr = (Piece->PieceColor == EPieceColor::White) ? TEXT("white") : TEXT("black");

        TSharedPtr<FJsonObject> PObj = MakeShared<FJsonObject>();
        PObj->SetStringField(TEXT("type"), TypeStr);
        PObj->SetStringField(TEXT("color"), ColorStr);
        PObj->SetNumberField(TEXT("row"), Piece->BoardPosition.X);
        PObj->SetNumberField(TEXT("col"), Piece->BoardPosition.Y);

        PiecesArray.Add(MakeShared<FJsonValueObject>(PObj));
    }

    Root->SetArrayField(TEXT("pieces"), PiecesArray);
    Root->SetStringField(TEXT("turn"), (CurrentTurn == EPlayerTurn::White) ? TEXT("white") : TEXT("black"));
    
  
    
    FString Body;
    {
        TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
        FJsonSerializer::Serialize(Root.ToSharedRef(), Writer);
    }

    // HTTP POST to AIServerUrl
    TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(AIServerUrl);
    Request->SetVerb(TEXT("POST"));
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetHeader(TEXT("Accept"), TEXT("application/json"));
    Request->SetContentAsString(Body);
    Request->SetTimeout(30.0f); // seconds

    UE_LOG(LogTemp, Log, TEXT("AI request to %s with payload: %s"), *AIServerUrl, *Body);

    Request->OnProcessRequestComplete().BindLambda([this](FHttpRequestPtr Req, FHttpResponsePtr Response, bool bSucceeded)
    {
        if (!bSucceeded || !Response.IsValid())
        {
            int32 Code = Response.IsValid() ? Response->GetResponseCode() : -1;
            FString ErrBody = Response.IsValid() ? Response->GetContentAsString() : TEXT("<no body>");
            UE_LOG(LogTemp, Warning, TEXT("AI request failed or no response. Code=%d, Body=%s"), Code, *ErrBody);
            return;
        }
        const int32 Code = Response->GetResponseCode();
        if (Code != 200)
        {
            const FString ErrBody = Response->GetContentAsString();
            UE_LOG(LogTemp, Warning, TEXT("AI server returned HTTP %d, Body: %s"), Code, *ErrBody);
            return;
        }

        const FString RespStr = Response->GetContentAsString();
        TSharedPtr<FJsonObject> RespObj;
        TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(RespStr);
        if (!FJsonSerializer::Deserialize(Reader, RespObj) || !RespObj.IsValid())
        {
            UE_LOG(LogTemp, Warning, TEXT("Failed to parse AI response JSON"));
            return;
        }

        // Expect: { uci, from_row, from_col, to_row, to_col, promotion? }
        auto InBounds = [](int32 r, int32 c) { return r >= 0 && r < 8 && c >= 0 && c < 8; };

        const int32 FromRow = RespObj->GetIntegerField(TEXT("from_row"));
        const int32 FromCol = RespObj->GetIntegerField(TEXT("from_col"));
        const int32 ToRow   = RespObj->GetIntegerField(TEXT("to_row"));
        const int32 ToCol   = RespObj->GetIntegerField(TEXT("to_col"));
        FString PromoStr = RespObj->GetStringField(TEXT("promotion"));  // "" or null if none

        if (!InBounds(FromRow, FromCol) || !InBounds(ToRow, ToCol))
        {
            UE_LOG(LogTemp, Warning, TEXT("AI move out of bounds: (%d,%d)->(%d,%d)"), FromRow, FromCol, ToRow, ToCol);
            return;
        }

        EPieceType PromoType = EPieceType::Pawn;  // Default: none
        if (!PromoStr.IsEmpty())
        {
            if (PromoStr == TEXT("q"))      PromoType = EPieceType::Queen;
            else if (PromoStr == TEXT("r")) PromoType = EPieceType::Rook;
            else if (PromoStr == TEXT("b")) PromoType = EPieceType::Bishop;
            else if (PromoStr == TEXT("n")) PromoType = EPieceType::Knight;
            else
            {
                UE_LOG(LogTemp, Warning, TEXT("Unknown promotion: %s"), *PromoStr);
                return;
            }
        }

        if (!ChessBoard) return;

        const FIntPoint From(FromRow, FromCol);
        const FIntPoint To(ToRow, ToCol);

        if (ChessBoard->MovePiece(From, To, PromoType))
        {
            UE_LOG(LogTemp, Log, TEXT("AI move applied: (%d,%d)->(%d,%d)"), FromRow, FromCol, ToRow, ToCol);
            // Switch back to human after AI move
            SwitchTurn();
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("AI move rejected by board: (%d,%d)->(%d,%d)"), FromRow, FromCol, ToRow, ToCol);
        }
    });

    Request->ProcessRequest();
}