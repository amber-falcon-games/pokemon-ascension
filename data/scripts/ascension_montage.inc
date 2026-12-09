@ Pokémon Ascension F038d (D057): the opening montage (Adventure Design M01–M04).
@ Non-interactive: text is shown with message/waitmessage/delay (never \p), and START skips to the
@ truck (Task_MontageSkip in src/ascension_montage.c). Each scene is its own map; the player is an
@ invisible camera. Draft text, for the owner to review.

AscensionMontage_OnWarpTable::
	map_script_2 VAR_TEMP_0, 0, AscensionMontage_EventScript_HidePlayer
	.2byte 0

AscensionMontage_EventScript_HidePlayer::
	special Ascension_Montage_HidePlayer
	end

@ A Pokémon lunges one tile and holds there (the attack), then steps back.
AscensionMontage_Movement_LungeRight::
	lock_facing_direction
	walk_faster_right
	step_end

AscensionMontage_Movement_BackLeft::
	walk_slow_left
	unlock_facing_direction
	step_end

AscensionMontage_Movement_LungeLeft::
	lock_facing_direction
	walk_faster_left
	step_end

AscensionMontage_Movement_BackRight::
	walk_slow_right
	unlock_facing_direction
	step_end

@ Owner playtest (a049): faster moves for the M01 battle.
AscensionMontage_Movement_DashRight::
	lock_facing_direction
	walk_faster_right
	walk_faster_right
	step_end

AscensionMontage_Movement_DashLeft::
	lock_facing_direction
	walk_faster_left
	walk_faster_left
	step_end

AscensionMontage_Movement_DashBackLeft::
	walk_fast_left
	walk_fast_left
	unlock_facing_direction
	step_end

AscensionMontage_Movement_DashBackRight::
	walk_fast_right
	walk_fast_right
	unlock_facing_direction
	step_end

AscensionMontage_Movement_WindUpLeft::
	jump_in_place_left
	jump_in_place_left
	step_end

AscensionMontage_Movement_HitFromLeft::
	jump_in_place_left
	step_end

AscensionMontage_Movement_HitFromRight::
	jump_in_place_right
	step_end

AscensionMontage_Movement_Exclaim::
	emote_exclamation_mark
	step_end

@ D082: an altar facing up shows its lit frame (the symbol and recesses glow).
AscensionMontage_Movement_AltarGlow::
	face_up
	step_end

AscensionMontage_Movement_FaceLeft::
	face_left
	step_end

AscensionMontage_Movement_FaceRight::
	face_right
	step_end

AscensionMontage_Movement_FaceUp::
	face_up
	step_end

AscensionMontage_Movement_FaceDown::
	face_down
	step_end

AscensionMontage_Movement_WalkUp::
	walk_up
	step_end

AscensionMontage_Movement_Delay::
	delay_16
	delay_16
	step_end
