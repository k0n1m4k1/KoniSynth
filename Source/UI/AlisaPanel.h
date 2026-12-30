// KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
// Panel de las Alisa (motor 20): la cara del modelo elegido en la cabecera del módulo (alModel). La incluye
// KoniSynth.cpp tras UI/DevicePanel.h. No es una cabecera independiente.
#pragma once

#include "Alisa1377Face.h"
#include "Alisa1387Face.h"

class AlisaPanel : public juce::Component, private juce::Timer
{
public:
    explicit AlisaPanel (KoniSynthProcessor& processorToUse)
        : processor (processorToUse),
          model (*processorToUse.apvts.getRawParameterValue ("alModel"))
    {
        showFace();
        startTimerHz (30);
    }

    void resized() override { face->setBounds (getLocalBounds()); }

private:
    Alisa::Model chosenModel() const { return (Alisa::Model) juce::roundToInt (model.load()); }

    // Solo existe la cara a la vista. Los valores están en los parámetros: al volver, sigue como estaba
    void showFace()
    {
        shownModel = chosenModel();
        if (shownModel == Alisa::Model::alisa1377)
            face = std::make_unique<Alisa1377Face> (processor);
        else
            face = std::make_unique<Alisa1387Face> (processor);
        addAndMakeVisible (*face);
        resized();
    }

    void timerCallback() override
    {
        if (chosenModel() != shownModel)
            showFace();
    }

    KoniSynthProcessor& processor;
    std::atomic<float>& model;
    Alisa::Model shownModel = Alisa::Model::alisa1377;
    std::unique_ptr<AlisaFace> face;
};
