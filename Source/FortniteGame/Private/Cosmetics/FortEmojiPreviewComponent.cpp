// Copyright Epic Games, Inc. All Rights Reserved.

#include "Cosmetics/FortEmojiPreviewComponent.h"

void UFortEmojiPreviewComponent::PushPreviewEmoji(const UAthenaEmojiItemDefinition* EmojiItem)
{
	PreviewEmojiQueue.Enqueue(EmojiItem);
}

const UAthenaEmojiItemDefinition* UFortEmojiPreviewComponent::ConsumePreviewEmoji()
{
	const UAthenaEmojiItemDefinition* PreviewEmoji = nullptr;
	while (!PreviewEmojiQueue.IsEmpty())
	{
		PreviewEmojiQueue.Dequeue(PreviewEmoji);
	}

	return PreviewEmoji;
}
