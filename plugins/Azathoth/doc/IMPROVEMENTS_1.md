En examinant l’architecture actuelle du code (Azathoth.cpp et AzathothPresets.h), le moteur est déjà très complet, mais il subsiste cinq manques concrets — trois sur le plan acoustique/metering et deux sur l’ergonomie en session — ainsi que des fonctions qu’il faut au contraire continuer d’exclure.

1. Un témoin d’activité du Safety Clipper (Output Peak / Clip LED)
C’est le principal angle mort visuel du plugin actuel :

Le bargraphe kMeterAutoGain surveille uniquement la saturation en entrée (-0.5 dBFS).

Une fois le signal calibré à -18 dBFS, si tu ajoutes +4 dB de Low Boost Pultec et de l’Iron Drive, le Safety Clipper (-0.3 dBFS) en fin de chaîne peut raboter 3 ou 4 dB de crêtes sur le kick sans qu’aucune LED ne te prévienne. Sur les petits haut-parleurs de la MPC Live II, cette perte de punch passe facilement inaperçue.

Ce qu’il manque : Une simple LED de crête en sortie (ex. ambre quand le clipper mord de 0 à 2 dB, rouge au-delà de 2 dB) ou l’intégration de cette alerte dans un des bargraphes existants.

2. La persistance du mode LOCK au changement de preset
Dans AzathothPresets.h, tous les presets enregistrent AutoGain = 1.0f (AUTO).

Le problème en session : Tu lances ton drop, tu calibres en AUTO, tu bascules sur LOCK pour figer le gain, puis tu fais défiler MST_Open, MST_Iron et PSY_Laser pour comparer. À chaque changement de preset, le plugin repasse tout seul en AUTO et annule ton verrouillage.

Ce qu’il manque : Exclure kAutoGainMode (et idéalement kMatchOut et kAudition) du rappel de preset, ou ajouter un verrou global pour que la calibration reste figée pendant toute l’audition des presets.

3. Une compression de bus douce sur le Mid / Master (Punch Glue)
Actuellement, seul le canal Side dispose d’un compresseur (Side Glue). Le canal Mid et le bus global n’ont que la saturation (Iron Drive) et l’écrêtage final (Safety Clip).

Sur un bus batterie (BUS_Drums) ou un master club (MST_Club_PA), il manque une compression de cohésion légère (attaque lente 15–30 ms pour laisser passer l’impact du kick et de la caisse claire, relâchement automatique, ratio doux 1.5:1 ou 2:1) pour souder les transitoires avant d’attaquer le clipper, sans devoir sacrifier un deuxième slot d’insert MPC pour un compresseur.

4. Un réglage de balance L/R et d’inversion de phase (Ø)
Sur MPC, les samples vinyle, les boucles stéréo ou les synthés analogiques externes présentent fréquemment un léger décalage de niveau entre la gauche et la droite (0,5 à 1,5 dB) ou une inversion de polarité sur un canal.

Ajouter un trim de Balance L/R (±3 dB) et un inverseur de phase sur un canal coûte deux multiplications par échantillon (0 % CPU) et évite d’ouvrir un utilitaire externe juste pour recentrer une source bancale avant le traitement Mid/Side.

5. Un filtre coupe-haut doux (LPF 12 dB/oct, 12–22 kHz / Off)
Tu as prévu un Sub HPF (20–120 Hz) en entrée pour nettoyer l’infra-grave avant le Pultec, mais il n’y a pas son pendant dans l’extrême aigu.

Un filtre passe-bas doux débrayable (Off par défaut, réglable entre 12 et 22 kHz) permet de couper les résidus numériques agressifs ou l’aliasing de vieux samples 12-bit / synthés FM avant qu’ils n’excitent l’Iron Drive ou la Dynamic Air.


Oui autogain lock ça m'ai cassé les pieds en effet.

Deux mécanismes dans Azathoth.cpp cassent le verrouillage LOCK en session MPC :

isBulkLoading() au changement de preset : Quand tu fais défiler les presets (setProgram), la boucle de chargement applique AutoGain = 1.0f (AUTO) depuis kFactoryPresets et écrase ton LOCK.

autoGain_.reset() sur Stop/Play : Si reset() remet lockedGain à 1.0f, chaque relance de lecture de la MPC efface le gain calibré.

Correctif propre dans Azathoth.cpp
L'idée est de mémoriser l'état pinnedAgMode_ dès que tu touches manuellement au sélecteur Auto-Gain (!isBulkLoading()). Tant qu'il vaut kLock (2), parameterChanged() bloque toute réinitialisation vers AUTO lors du défilement des presets, tout en sauvegardant pinnedAgMode_ et lockedGain dans le bloc "AZTB" pour que la sauvegarde/reouverture d'un projet MPC reste fidèle à 100 %.

1. Dans parameterChanged() (Azathoth.cpp)
C++
    void parameterChanged(int index, float plainValue) override
    {
        if (applyingMacros_ || index < 0 || index >= kNumParams) return;

        // Chargement de preset : préserver LOCK s'il a été verrouillé par l'utilisateur
        if (isBulkLoading())
        {
            if (index == kAutoGainMode && pinnedAgMode_ == InputAutoGain::kLock)
            {
                const float lockVal = (float)InputAutoGain::kLock;
                set(kAutoGainMode, lockVal);
                baseParams_[kAutoGainMode] = lockVal;
                return;
            }
            baseParams_[index] = plainValue;
            return;
        }

        if (index == kOutputTrim)
        {
            baseParams_[kOutputTrim] = plainValue;
            return;
        }

        if (index == kAutoGainMode)
        {
            pinnedAgMode_ = clamp((int)std::lround(plainValue), 0, 2);
            baseParams_[kAutoGainMode] = (float)pinnedAgMode_;
            return;
        }

        if (index == kMacroWeight || index == kMacroSpace || index == kMacroIron)
        {
            applyMacros();
            return;
        }

        if (index >= kMeterAutoGain) return;

        baseParams_[index] = clampParam(index, plainValue - macroDelta(index));
    }
(Optionnel : appliquer exactement la même règle sur kMatchOut si tu veux qu'il reste figé pendant l'audition des presets.)

2. Persistance dans saveExtraState() / loadExtraState() (Azathoth.cpp)
Étendre le bloc "AZTB" de 29 à 31 floats (rétrocompatible avec les anciens chunks de 29 floats) :

C++
    void saveExtraState(std::vector<uint8_t>& out) override
    {
        out.clear();
        const int nBase = kMeterAutoGain; // 29
        const uint32_t count = (uint32_t)(nBase + 2);
        out.reserve(8 + count * 4);

        const char magic[4] = {'A', 'Z', 'T', 'B'};
        out.insert(out.end(), magic, magic + 4);
        for (int b = 0; b < 4; ++b) out.push_back((uint8_t)((count >> (8 * b)) & 0xFFu));

        auto writeFloat = [&](float v) {
            uint32_t bits = 0;
            std::memcpy(&bits, &v, 4);
            for (int b = 0; b < 4; ++b) out.push_back((uint8_t)((bits >> (8 * b)) & 0xFFu));
        };

        for (int k = 0; k < nBase; ++k) writeFloat(baseParams_[k]);
        writeFloat((float)pinnedAgMode_);
        writeFloat(autoGain_.getLockedGain());
    }

    void loadExtraState(const uint8_t* data, size_t size) override
    {
        if (!data || size < 8 || std::memcmp(data, "AZTB", 4) != 0) return;
        uint32_t count = 0;
        for (int b = 0; b < 4; ++b) count |= (uint32_t)data[4 + b] << (8 * b);
        if (count > (uint32_t)(kMeterAutoGain + 2) || size < 8 + (size_t)count * 4) return;

        auto readFloat = [&](uint32_t idx) {
            uint32_t bits = 0;
            for (int b = 0; b < 4; ++b) bits |= (uint32_t)data[8 + idx * 4 + b] << (8 * b);
            float v = 0.0f;
            std::memcpy(&v, &bits, 4);
            return v;
        };

        const uint32_t nBase = std::min<uint32_t>(count, (uint32_t)kMeterAutoGain);
        for (uint32_t k = 0; k < nBase; ++k)
        {
            float v = readFloat(k);
            if (std::isfinite(v)) baseParams_[k] = clampParam((int)k, v);
        }
        if (count >= (uint32_t)(kMeterAutoGain + 2))
        {
            float m = readFloat(kMeterAutoGain);
            float g = readFloat(kMeterAutoGain + 1);
            if (std::isfinite(m))
            {
                pinnedAgMode_ = clamp((int)std::lround(m), 0, 2);
                set(kAutoGainMode, (float)pinnedAgMode_);
            }
            if (std::isfinite(g) && g > 0.0f)
            {
                autoGain_.setLockedGain(g);
            }
        }
    }
3. Dans InputAutoGain::reset() (AzathothDsp.h)
Vérifier que reset() vide les états des filtres mais conserve lockedGain :

C++
    void reset() {
        hpfStateL  = 0.0f;
        hpfStateR  = 0.0f;
        rmsSq      = kTargetRms * kTargetRms;
        isTracking = false;
        inputClip  = false;
        // Conserver lockedGain intact lors d'un Stop/Play MPC
    }
Avec ça, dès que tu passes en LOCK après avoir calibré sur le drop, tu peux parcourir les 18 presets à la volée et relancer la lecture MPC autant de fois que tu veux sans perdre ni le verrouillage ni le gain calibré ; seul un retour manuel sur AUTO ou OFF libère le verrou.