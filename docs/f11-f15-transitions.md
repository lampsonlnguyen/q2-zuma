# F11–F15 transition and scoring pass

Directly inspected the user-supplied Zuma 1.0 IPG and the English manual JPEG, plus extracted frames from the supplied 13.87-second recording. The archive contains 76 stage records and temple counts 5/5/5/6/6/6/7/7/7/7/7/7/1. Twelve stages use dual-track maps. The final stage is 13-1 on map 21. The manual confirms the coin, single-shot combo rule, five-consecutive-shot chain bonus, and loss condition. It provides no scoring coefficients, extra-life threshold or exact animation timings.

F11: the current intro now renders the actual frog and skull and original level art on the actual map. The separate landscape scene shown in the video is not present as an identifiable standalone plane in the inspected archive. No imitation landscape is added.

F12: original sparkle frames play on collectible pickup/expiry. The gold coin itself remains an unresolved asset; the temporary gold sparkle marker is not the coin sprite.

F13/F14: each new shot resets earlier combo/gap/streak attribution to avoid an old shot's bonus carrying into a later shot. This conservative attribution may undercount overlapping reactions; numeric scoring, extra-life thresholds and movement constants are not recovered. Tests cover final-stage progression bounds.

F15: stage loss uses original skull animation frames and the actual track geometry instead of a generic text screen. Timing is reconstructed. The life decrement/checkpoint is saved before animation. Adventure completion explicitly returns to the original title after the victory screen, without using the completion sentinel as an array index. Original credits and victory choreography remain unavailable.

Title/menu positions and startup logo code are unchanged. The native IPG integration probe additionally checks temple count, final map and dual-track stage count. CI cannot validate the actual archive without providing it privately; run make check-ipg IPG=/path/to/Zuma.ipg on the user's machine. No proprietary assets are committed.
