// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 TamrielRenown Contributors
// See LICENSE.txt for the full GNU General Public License v3.0 text.

#include "Serialization.h"
#include "RenownManager.h"

namespace TamrielRenown
{
    void Serialization::Register()
    {
        auto* serde = SKSE::GetSerializationInterface();
        if (!serde) {
            SKSE::log::error("TamrielRenown: Failed to obtain SKSE SerializationInterface.");
            return;
        }

        serde->SetUniqueID(kCosaveUniqueID);
        serde->SetSaveCallback(OnSave);
        serde->SetLoadCallback(OnLoad);
        serde->SetRevertCallback(OnRevert);

        SKSE::log::info("TamrielRenown: Registered SKSE cosave serialization ('TMRN', v{}).", kCosaveVersion);
    }

    void Serialization::OnSave(SKSE::SerializationInterface* a_intfc)
    {
        if (!a_intfc) return;
        RenownManager::GetSingleton().SaveCosave(a_intfc);
    }

    void Serialization::OnLoad(SKSE::SerializationInterface* a_intfc)
    {
        if (!a_intfc) return;
        RenownManager::GetSingleton().LoadCosave(a_intfc);
    }

    void Serialization::OnRevert(SKSE::SerializationInterface*)
    {
        RenownManager::GetSingleton().ResetStateForRevert();
    }
}
