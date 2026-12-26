#ifndef COLLIDER_WORKSHOP_H
#define COLLIDER_WORKSHOP_H

#include "collider.hpp"
#include "sprite.hpp"


class ColliderWorkshop {
public:
    std::vector<Sprite> sprites;
    // for every sprite
    bool linearFiltering = true;

    // sound settings
    bool playHitSounds = true;
    bool onlyHardHits = true;

    int colliderSmoothSteps = 2;
    float colliderAlphaThreshold = 0.5f;
    float douglasPeuckerEpsilon = 1.65f;

    std::string   defaultPhysicsMaterialAssetPath;
    SoundMaterial defaultSoundMaterial = SoundMaterial::rock;
    bool          defaultIsCustomHitSound = false;
    std::string   defaultCustomHitSoundName;
    bool          defaultIsSolid = false;
};

#endif //COLLIDER_WORKSHOP_H
