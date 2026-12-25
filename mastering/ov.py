# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Modelos de IA de Audacity (plugin OpenVINO de Intel) desde Python, sin instalar nada: se llama con ctypes a la API en C de
# las DLL que trae Audacity (openvino_c.dll). Los modelos se leen en su sitio y no se modifican.
# Carpeta de Audacity: variable AUDACITY_DIR o las rutas habituales. Solo Windows.
# Firmas de la API en C: https://docs.openvino.ai/2024/api/c_cpp_api/group__ov__c__api.html
import ctypes as C, os, tempfile
import numpy as np

_P = C.c_void_p
# ov_element_type_e de la API en C 2024.6, comprobado con los tipos de entrada de los modelos
_TYPES = {5: np.float32, 10: np.int32, 11: np.int64}
_CODES = {np.dtype (v): k for k, v in _TYPES.items()}

class _Shape (C.Structure): _fields_ = [('rank', C.c_int64), ('dims', C.POINTER (C.c_int64))]
class _Dim (C.Structure): _fields_ = [('min', C.c_int64), ('max', C.c_int64)]
class _PShape (C.Structure): _fields_ = [('rank', _Dim), ('dims', C.POINTER (_Dim))]

def audacity():
    """Carpeta de Audacity con el plugin OpenVINO y sus modelos."""
    pf = os.environ.get ('ProgramFiles', r'C:\Program Files')
    for d in filter (None, (os.environ.get ('AUDACITY_DIR'), os.path.join (pf, 'Audacity3'), os.path.join (pf, 'Audacity'))):
        if os.path.isdir (os.path.join (d, 'openvino-models')) and os.path.isfile (os.path.join (d, 'openvino_c.dll')): return d
    raise RuntimeError ('no se encuentra Audacity con el plugin OpenVINO y sus modelos (variable AUDACITY_DIR)')

def model_path (*p):
    f = os.path.join (audacity(), 'openvino-models', *p)
    if not os.path.isfile (f): raise RuntimeError ('falta el modelo ' + f)
    return f

def cache():
    """Modelos ya compilados para la GPU (compilar tarda; la segunda vez se leen de aquí). Se puede borrar cuando se quiera."""
    d = os.environ.get ('KONI_OV_CACHE') or os.path.join (tempfile.gettempdir(), 'konisynth-ov-cache'); os.makedirs (d, exist_ok=True)
    return d

def load_dll (name):
    d = audacity(); os.add_dll_directory (d)
    if d not in os.environ['PATH']: os.environ['PATH'] = d + os.pathsep + os.environ['PATH']   # dependencias de los plugins de OpenVINO
    return C.CDLL (os.path.join (d, name))

_lib = _core = None
def lib():
    global _lib, _core
    if _lib is None:
        _lib = load_dll ('openvino_c.dll'); _lib.ov_get_last_err_msg.restype = C.c_char_p; _core = _P()
        ok (_lib.ov_core_create (C.byref (_core)))
    return _lib

def ok (r):
    if r: raise RuntimeError (f'OpenVINO {r}: ' + (_lib.ov_get_last_err_msg() or b'').decode (errors='replace')[:600])

def devices():
    class D (C.Structure): _fields_ = [('n', C.POINTER (C.c_char_p)), ('s', C.c_size_t)]
    l = lib(); d = D(); ok (l.ov_core_get_available_devices (_core, C.byref (d)))
    return [d.n[i].decode() for i in range (d.s)]

def pick (device):
    """'auto' = GPU si la hay (Intel), si no CPU."""
    return device if device != 'auto' else next ((d for d in devices() if d.startswith ('GPU')), 'CPU')

class Model:
    """Modelo compilado. Entradas y salidas, en el orden del modelo o por nombre.
    reshape: {nombre o índice de entrada: forma} antes de compilar. weights: fichero de pesos común a varios .xml."""
    def __init__ (s, xml, device='CPU', reshape=None, weights=None):
        l = lib(); m = _P(); ok (l.ov_core_read_model (_core, xml.encode(), weights.encode() if weights else None, C.byref (m)))
        if reshape:
            n = len (reshape); P = s._ports (m, 'input'); names = (C.c_char_p * n) (*[(P[k] if isinstance (k, int) else k).encode() for k in reshape]); sh = (_PShape * n)()
            for i, v in enumerate (reshape.values()):
                ok (l.ov_partial_shape_create_static (C.c_int64 (len (v)), (C.c_int64 * len (v)) (*v), C.byref (sh[i])))
            ok (l.ov_model_reshape (m, names, sh, C.c_size_t (n)))
        c = _P()
        if device.startswith ('GPU'):
            ok (l.ov_core_compile_model (_core, m, device.encode(), C.c_size_t (2), C.byref (c), C.c_char_p (b'CACHE_DIR'), C.c_char_p (cache().encode())))
        else:
            ok (l.ov_core_compile_model (_core, m, device.encode(), C.c_size_t (0), C.byref (c)))
        s.inputs = s._ports (m, 'input'); s.outputs = s._ports (m, 'output'); l.ov_model_free (m)
        s.req = _P(); ok (l.ov_compiled_model_create_infer_request (c, C.byref (s.req))); s.c = c; s.keep = {}; s.device = device

    @staticmethod
    def _ports (m, kind):
        l = lib(); n = C.c_size_t(); ok (getattr (l, f'ov_model_{kind}s_size') (m, C.byref (n))); R = []
        for i in range (n.value):
            p = _P(); nm = C.c_char_p(); ok (getattr (l, f'ov_model_const_{kind}_by_index') (m, C.c_size_t (i), C.byref (p)))
            R.append (nm.value.decode() if l.ov_port_get_any_name (p, C.byref (nm)) == 0 and nm.value else str (i)); l.ov_output_const_port_free (p)
        return R

    def bind (s, name, a):
        """Fija una entrada a la memoria de `a` (sin copia): escribir después en `a` cambia la entrada."""
        l = lib(); i = name if isinstance (name, int) else s.inputs.index (name)
        assert a.flags.c_contiguous and a.dtype in _CODES
        t = _P(); sh = _Shape (a.ndim, (C.c_int64 * a.ndim) (*a.shape))
        ok (l.ov_tensor_create_from_host_ptr (_CODES[a.dtype], sh, a.ctypes.data_as (_P), C.byref (t)))
        ok (l.ov_infer_request_set_input_tensor_by_index (s.req, C.c_size_t (i), t)); l.ov_tensor_free (t); s.keep[i] = a

    def out (s, i, copy=True):
        l = lib(); i = i if isinstance (i, int) else s.outputs.index (i); t = _P(); sh = _Shape(); e = C.c_int(); d = _P()
        ok (l.ov_infer_request_get_output_tensor_by_index (s.req, C.c_size_t (i), C.byref (t))); ok (l.ov_tensor_get_shape (t, C.byref (sh)))
        ok (l.ov_tensor_get_element_type (t, C.byref (e))); ok (l.ov_tensor_data (t, C.byref (d))); shape = [sh.dims[k] for k in range (sh.rank)]
        T = np.dtype (_TYPES[e.value]); n = int (np.prod (shape)); a = np.frombuffer ((C.c_char * (n * T.itemsize)).from_address (d.value), T).reshape (shape)
        a = a.copy() if copy else a; l.ov_shape_free (C.byref (sh)); l.ov_tensor_free (t)
        return a

    def infer (s): ok (lib().ov_infer_request_infer (s.req))

    def __call__ (s, *a, **k):
        for i, v in list (enumerate (a)) + list (k.items()):
            T = np.int64 if np.issubdtype (np.asarray (v).dtype, np.integer) else np.float32
            s.bind (i, np.ascontiguousarray (v, T))
        s.infer(); r = [s.out (i) for i in range (len (s.outputs))]
        return r[0] if len (r) == 1 else r

if __name__ == '__main__':
    print ('Audacity:', audacity()); print ('dispositivos:', ' '.join (devices())); print ('caché:', cache())
