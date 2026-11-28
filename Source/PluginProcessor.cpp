#include "PluginProcessor.h"
#include "EditorComponent.h"

#include <algorithm>
#include <cmath>

AcidTB303AudioProcessor::AcidTB303AudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    , apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    cutoffParam    = apvts.getRawParameterValue (cutoffParamId);
    resonanceParam = apvts.getRawParameterValue (resonanceParamId);
    decayParam     = apvts.getRawParameterValue (decayParamId);
    accentParam    = apvts.getRawParameterValue (accentParamId);
    waveformParam  = apvts.getRawParameterValue (waveformParamId);
    glideTimeParam = apvts.getRawParameterValue (glideTimeParamId);
    seqOnParam     = apvts.getRawParameterValue (seqOnParamId);
}

AcidTB303AudioProcessor::~AcidTB303AudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout AcidTB303AudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Cutoff : plage et "skew" (courbe de reponse du slider) pensees pour
    // un ressenti musical -- la majorite du mouvement du slider se passe
    // dans le bas/medium du spectre, la ou se joue l'essentiel du son acid.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { cutoffParamId, 1 },
        "Cutoff",
        juce::NormalisableRange<float> (20.0f, 5000.0f, 0.01f, 0.3f),
        800.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));

    // Resonance : 0 a 1 = plage "normale", jusqu'a 1.3 pour pousser dans
    // l'auto-oscillation franche (cf. DiodeLadderFilter::setResonance).
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { resonanceParamId, 1 },
        "Resonance",
        juce::NormalisableRange<float> (0.0f, 1.3f, 0.001f),
        0.5f));

    // Decay : de tres court/percussif a plusieurs secondes de traine.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { decayParamId, 1 },
        "Decay",
        juce::NormalisableRange<float> (0.02f, 3.0f, 0.001f, 0.4f),
        0.3f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    // Accent : amplifie l'effet de la velocite MIDI sur l'enveloppe de
    // filtre et le volume. Le sequenceur interne avec accent par pas
    // viendra en Phase 3 ; pour l'instant, c'est la velocite de la note
    // MIDI jouee qui determine l'intensite de l'accent applique.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { accentParamId, 1 },
        "Accent",
        juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
        0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { waveformParamId, 1 },
        "Waveform",
        juce::StringArray { "Saw", "Square" },
        0));

    // Glide (portamento) : duree du slide applique en legato (nouvelle note
    // jouee avant que la precedente soit relachee). 0 = legato "sec" (saut
    // de hauteur instantane, comme en Phase 2). Valeur par defaut proche du
    // temps de slide approximatif du vrai TB-303 (~60 ms).
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { glideTimeParamId, 1 },
        "Glide",
        juce::NormalisableRange<float> (0.0f, 0.5f, 0.001f, 0.5f),
        0.06f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    // Seq : active/desactive le sequenceur interne 16 pas (Phase 3.3). Si
    // actif, le clavier MIDI/virtuel est ignore et la lecture est calee
    // sur le tempo/transport de l'hote (play/stop + BPM d'Ableton).
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { seqOnParamId, 1 },
        "Seq",
        false));

    return { params.begin(), params.end() };
}

void AcidTB303AudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;

    oscillator.setSampleRate (sampleRate);
    filter.setSampleRate (sampleRate);
    filter.reset();
    envelope.setSampleRate (sampleRate);

    heldNotes.clear();
    currentNote = -1;
    currentVelocity01 = 0.0f;
    voiceActive = false;

    lastTriggeredSequencerStep = -1;
    sequencerCurrentStep = -1;
}

void AcidTB303AudioProcessor::releaseResources()
{
}

bool AcidTB303AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void AcidTB303AudioProcessor::handleNoteOn (int midiNote, float velocity01)
{
    // Retire la note de la pile si elle y etait deja (cas d'un re-appui
    // rapide de la meme touche), puis la remet en tete : priorite
    // "derniere note jouee", classique sur un synthe mono.
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), midiNote), heldNotes.end());
    heldNotes.push_back (midiNote);

    // Legato : une touche est deja physiquement maintenue au moment ou
    // celle-ci arrive (note-on qui chevauche une note encore tenue) ->
    // c'est un "slide" a la TB-303 : la hauteur glisse vers la nouvelle
    // note, mais l'enveloppe ne redemarre pas et la phase de l'oscillateur
    // n'est pas remise a zero (continuite du son, pas de clic).
    const bool legato = voiceActive;

    currentNote       = midiNote;
    currentVelocity01 = velocity01;
    voiceActive       = true;

    const double targetHz = juce::MidiMessage::getMidiNoteInHertz (midiNote);

    if (legato)
    {
        oscillator.glideToFrequency (targetHz);
    }
    else
    {
        oscillator.setFrequency (targetHz);
        oscillator.resetPhase();
    }

    // IMPORTANT : l'enveloppe se redeclenche a CHAQUE note-on, qu'il y ait
    // glide (legato) ou non -- seule la hauteur glisse en continu en
    // legato ; l'attaque/decay, elle, repart a zero a chaque nouvelle
    // touche. Sans ca, une note jouee en legato glisse en hauteur mais ne
    // "ressort" pas (elle hérite de la decay deja bien tombee de la note
    // precedente), et une fois cette decay a ~0, plus aucune note en
    // legato n'est audible tant qu'une touche reste maintenue.
    envelope.trigger();
}

void AcidTB303AudioProcessor::handleNoteOff (int midiNote)
{
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), midiNote), heldNotes.end());

    if (midiNote != currentNote)
        return; // une autre note est deja la note active au premier plan

    if (! heldNotes.empty())
    {
        // Reprend la note precedente encore maintenue, en glissant vers
        // elle (meme logique de legato que dans handleNoteOn) plutot que
        // de sauter instantanement. Meme raison qu'en legato : on
        // redeclenche l'enveloppe pour que cette note reste audible meme
        // si la decay precedente est deja bien tombee.
        currentNote = heldNotes.back();
        oscillator.glideToFrequency (juce::MidiMessage::getMidiNoteInHertz (currentNote));
        envelope.trigger();
    }
    else
    {
        // Plus aucune touche maintenue : on NE coupe PAS le son. Comme sur
        // le vrai TB-303, l'enveloppe de decay continue jusqu'au bout,
        // independamment du relachement de la touche.
        voiceActive = false;
    }
}

void AcidTB303AudioProcessor::sequencerTriggerStep (int stepIndex)
{
    auto& step = sequencerSteps[(size_t) stepIndex];

    if (! step.enabled.load())
        return; // pas "silencieux" : la note/l'enveloppe en cours continue normalement, sans rien redeclencher

    const double targetHz = juce::MidiMessage::getMidiNoteInHertz (step.note.load());

    if (step.slide.load())
    {
        oscillator.glideToFrequency (targetHz);
    }
    else
    {
        oscillator.setFrequency (targetHz);
        oscillator.resetPhase();
    }

    // Meme regle que pour le clavier (Phase 3.1) : l'enveloppe se
    // redeclenche a chaque pas joue, slide ou non.
    envelope.trigger();

    currentNote = step.note.load();

    // Reutilise le pipeline d'accent deja en place (bouton Accent x
    // "velocite") : un pas accentue utilise une velocite effective haute,
    // un pas normal une velocite moderee.
    currentVelocity01 = step.accent.load() ? 1.0f : 0.6f;
    voiceActive       = true;
}

void AcidTB303AudioProcessor::processSequencer (int numSamples)
{
    bool   hostIsPlaying    = false;
    double bpm              = 120.0;
    double ppqAtBlockStart  = 0.0;

    if (auto* currentPlayHead = getPlayHead())
    {
        if (auto position = currentPlayHead->getPosition())
        {
            hostIsPlaying = position->getIsPlaying();

            if (auto bpmOpt = position->getBpm())
                bpm = *bpmOpt;

            if (auto ppqOpt = position->getPpqPosition())
                ppqAtBlockStart = *ppqOpt;
        }
    }

    if (! hostIsPlaying)
    {
        // Transport arrete : on n'avance plus et on se re-synchronisera
        // proprement (sans "sauter" un pas) a la reprise de lecture. Le
        // son en cours n'est pas coupe pour autant (meme logique que le
        // relachement de touche : la decay va simplement a son terme).
        lastTriggeredSequencerStep = -1;
        return;
    }

    // 1 pas de sequenceur = une double-croche = 1/4 de noire.
    constexpr double stepsPerQuarterNote = 4.0;

    const double stepsPerSample          = (bpm / 60.0) / currentSampleRate * stepsPerQuarterNote;
    const double stepPositionAtBlockStart = ppqAtBlockStart * stepsPerQuarterNote;

    for (int n = 0; n < numSamples; ++n)
    {
        const double stepPosition = stepPositionAtBlockStart + (double) n * stepsPerSample;
        const int    rawStepIndex = (int) std::floor (stepPosition);
        const int    stepIndex    = ((rawStepIndex % sequencerNumSteps) + sequencerNumSteps) % sequencerNumSteps;

        if (stepIndex != lastTriggeredSequencerStep)
        {
            sequencerTriggerStep (stepIndex);
            lastTriggeredSequencerStep = stepIndex;
            sequencerCurrentStep      = stepIndex;
        }
    }
}

void AcidTB303AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels  = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Doit etre mis a jour AVANT tout declenchement de note ci-dessous :
    // glideToFrequency() lit la duree de glide courante au moment de l'appel.
    oscillator.setGlideTimeSeconds ((double) glideTimeParam->load());

    const bool sequencerOn = seqOnParam->load() > 0.5f;

    if (sequencerOn)
    {
        // Mode sequenceur : le clavier MIDI/virtuel est ignore, la lecture
        // est pilotee par processSequencer() ci-dessous (calee sur le
        // tempo/transport de l'hote).
        processSequencer (buffer.getNumSamples());
    }
    else
    {
        // Mode clavier (comportement des Phases 2/3.1/3.2, inchange) :
        // injecte les notes jouees depuis le clavier virtuel a l'ecran dans
        // le meme buffer MIDI que les eventuelles notes venant d'Ableton /
        // d'un controleur physique, pour qu'elles passent par exactement le
        // meme chemin de traitement ci-dessous.
        keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

        // Simplification actuelle : tous les evenements du buffer sont
        // appliques "en bloc" avant de generer l'audio, donc le
        // declenchement n'est pas rigoureusement cale a l'echantillon pres
        // a l'interieur d'un buffer. Suffisant pour les premiers tests au
        // clavier MIDI ; a affiner plus tard si besoin (traitement
        // evenement par evenement avec sous-blocs).
        for (const auto metadata : midiMessages)
        {
            const auto message = metadata.getMessage();

            if (message.isNoteOn())
                handleNoteOn (message.getNoteNumber(), message.getFloatVelocity());
            else if (message.isNoteOff())
                handleNoteOff (message.getNoteNumber());
        }
    }

    oscillator.setWaveform (waveformParam->load() < 0.5f ? acid::Waveform::saw : acid::Waveform::square);

    const float baseCutoffHz = cutoffParam->load();
    const float resonance01  = resonanceParam->load();
    const float accentAmount = accentParam->load();

    // L'accent n'a d'effet que sur la note en cours, proportionnellement a
    // sa velocite MIDI : accentAmount (parametre, 0-1) fixe l'intensite
    // maximale de ce boost, currentVelocity01 determine a quel point il
    // s'applique note par note. (Pour l'instant, la velocite vient du
    // clavier/controleur MIDI ; avec le sequenceur a 16 pas de la Phase
    // 3.3, chaque pas pourra porter son propre flag accent independant
    // de la velocite.)
    const float accentFactor = voiceActive ? (accentAmount * currentVelocity01) : 0.0f;

    // Sur le vrai 303, une note accentuee ne sonne pas juste "plus fort" :
    // elle est aussi plus sèche/percutante, la decay se refermant plus
    // vite. On raccourcit donc legerement le temps de decay en fonction de
    // l'intensite d'accent (jusqu'a -35 % a accent max), en plus du boost
    // de cutoff/volume ci-dessous.
    const float accentDecayScale = 1.0f - 0.35f * accentFactor;
    envelope.setDecayTime (decayParam->load() * accentDecayScale);

    const int numSamples = buffer.getNumSamples();
    auto* left  = buffer.getNumChannels() > 0 ? buffer.getWritePointer (0) : nullptr;
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int n = 0; n < numSamples; ++n)
    {
        const float envValue = envelope.getNextValue();

        // L'enveloppe module le cutoff vers le haut (balayage de filtre
        // caracteristique du 303) : +filterEnvDepthOctaves octaves au pic
        // de l'enveloppe, davantage si un accent est actif sur cette note.
        const float cutoffMod = baseCutoffHz
            * std::pow (2.0f, filterEnvDepthOctaves * envValue * (1.0f + accentFactor));

        filter.setCutoff ((double) cutoffMod);
        filter.setResonance ((double) resonance01);

        const float oscSample = oscillator.getNextSample();
        const float filtered  = filter.processSample (oscSample);

        // Amplitude pilotee directement par l'enveloppe (+ accent), avec
        // une legere marge de gain pour eviter l'ecretage sur les pics de
        // resonance/accent.
        const float amplitude  = envValue * (1.0f + accentFactor);
        const float outSample  = filtered * amplitude * 0.8f;

        if (left)  left[n]  = outSample;
        if (right) right[n] = outSample;
    }
}

juce::AudioProcessorEditor* AcidTB303AudioProcessor::createEditor()
{
    return new AcidTB303AudioProcessorEditor (*this);
}

void AcidTB303AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());

    // Le pattern du sequenceur (16 pas) n'est pas gere par l'apvts (ce ne
    // sont pas des parametres automatisables un par un) : on le serialise
    // nous-memes a cote, pour que le pattern soit bien sauvegarde/rechargé
    // avec le projet Ableton (ou le preset).
    auto* seqXml = xml->createNewChildElement ("Sequencer");
    for (int i = 0; i < sequencerNumSteps; ++i)
    {
        auto& step = sequencerSteps[(size_t) i];
        auto* stepXml = seqXml->createNewChildElement ("Step");
        stepXml->setAttribute ("index",   i);
        stepXml->setAttribute ("note",    step.note.load());
        stepXml->setAttribute ("enabled", step.enabled.load());
        stepXml->setAttribute ("accent",  step.accent.load());
        stepXml->setAttribute ("slide",   step.slide.load());
    }

    copyXmlToBinary (*xml, destData);
}

void AcidTB303AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));

    if (xmlState == nullptr)
        return;

    if (xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));

    if (auto* seqXml = xmlState->getChildByName ("Sequencer"))
    {
        for (auto* stepXml = seqXml->getChildByName ("Step"); stepXml != nullptr;
             stepXml = stepXml->getNextElementWithTagName ("Step"))
        {
            const int index = stepXml->getIntAttribute ("index", -1);

            if (index >= 0 && index < sequencerNumSteps)
            {
                auto& step = sequencerSteps[(size_t) index];
                step.note.store    (stepXml->getIntAttribute ("note", 36));
                step.enabled.store (stepXml->getBoolAttribute ("enabled", false));
                step.accent.store  (stepXml->getBoolAttribute ("accent", false));
                step.slide.store   (stepXml->getBoolAttribute ("slide", false));
            }
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AcidTB303AudioProcessor();
}
