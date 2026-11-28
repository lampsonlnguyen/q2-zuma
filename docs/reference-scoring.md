# Reference-based scoring reconstruction

The user authorized approximating unrecovered iPod behavior from online references. The 2006 iPod reviews confirm the general rules and coin pickups:
- https://www.macworld.com/article/181887/zuma.html
- https://www.pocketgamer.com/zuma/review-9955/

The contemporary Zuma Deluxe FAQ documents additive combo bonuses (100 points for the second explosion, 200 for the third), and coin points contributing to the Zuma meter:
- https://gamefaqs.gamespot.com/pc/924613-zuma-deluxe/faqs/41270

The player-authored speedrun guide lists 500/600/700 coin values by repeating temple group. Treat the omission of coins in stage 13 as provisional:
- https://www.speedrun.com/pt-BR/zuma_deluxe/guides/lo3k7

The 50,000-point extra-life threshold is documented for Zuma Deluxe:
- https://www.trueachievements.com/game/Zuma/walkthrough/2

The original IPG contains audio/zuma_extralife.wav, so extra-life awards use original audio. The existing checkpoint format accepts a sixth word for the highest awarded threshold; older five-word saves remain readable. This prevents farming extra lives by losing a stage and re-earning the same score. A maximum of 99 lives is a safety bound; HUD uses one original frog plus original numeric sprites above three lives. The existing gap bonus and streak limits are unchanged. The new bonus-inclusive meter may make some original IPG goals too easy, and requires gameplay validation.

Fix the earlier MIPS link error (__floatundisf) by converting the already-bounded loss-animation elapsed microseconds to unsigned before float conversion.

No title, splash, or proprietary asset is changed. Temple scene and coin graphics remain to be reconstructed separately; no AI-generated image is included in this commit.
