#include "DesktopTestHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void ADesktopTestHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}

	const float X = Canvas->ClipX * 0.5f;
	const float Y = Canvas->ClipY * 0.5f;
	const float Size = 8.f;
	DrawLine(X - Size, Y, X + Size, Y, FLinearColor::White, 2.f);
	DrawLine(X, Y - Size, X, Y + Size, FLinearColor::White, 2.f);

	DrawText(TEXT("DESKTOP TEST MODE   WASD move  |  Mouse look  |  Space jump  |  Hold left mouse grab  |  Right mouse throw"),
		FLinearColor(1.f, 1.f, 1.f, 0.8f), 16.f, 16.f, GEngine->GetSmallFont());
}
