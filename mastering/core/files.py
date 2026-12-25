# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Reglas comunes a los ficheros de salida de las herramientas.
import os


def require_new_file(path):
    """Las herramientas nunca sobrescriben: una versión nueva lleva un nombre nuevo."""
    if os.path.exists(path):
        raise FileExistsError(f"ya existe, no se sobrescribe: {path}")


def require_empty_folder(path):
    if os.path.isdir(path) and os.listdir(path):
        raise FileExistsError(f"la carpeta no está vacía, no se sobrescribe: {path}")
