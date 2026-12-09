#ifndef GUARD_BATTLE_SPRITE_OPPONENT_H
#define GUARD_BATTLE_SPRITE_OPPONENT_H

void SpriteCB_WildMon(struct Sprite *sprite);
void SpriteCallbackDummy_2(struct Sprite *sprite);
void SpriteCB_FaintOpponentMon(struct Sprite *sprite);
void SpriteCB_ShowAsMoveTarget(struct Sprite *sprite);
void SpriteCB_HideAsMoveTarget(struct Sprite *sprite);
void SpriteCB_OpponentMonFromBall(struct Sprite *sprite);

extern const struct OamData gOamData_BattleSpriteOpponentSide;

#endif // GUARD_BATTLE_SPRITE_OPPONENT_H
