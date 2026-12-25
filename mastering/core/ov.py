# KoniSynth - Copyright (C) 2026 @k0n1m4k1 - GNU AGPLv3 with additional terms under section 7 (see LICENSE and ADDITIONAL-TERMS.txt)
# Modelos de IA de Audacity (efectos OpenVINO de Intel) desde Python, sin instalar nada: se llama con ctypes a la API en
# C de las DLL que trae Audacity (openvino_c.dll). Los modelos se leen en su sitio y no se modifican. Las rutas las da
# paths.py. Solo Windows.
#
# Firmas de la API en C: https://docs.openvino.ai/2024/api/c_cpp_api/group__ov__c__api.html
import ctypes as C
import os

import numpy as np

from . import paths

# ov_element_type_e de la API en C 2024.6, comprobado con los tipos de entrada de los modelos
_NUMPY_TYPE = {5: np.float32, 10: np.int32, 11: np.int64}
_ELEMENT_CODE = {np.dtype(numpy_type): code for code, numpy_type in _NUMPY_TYPE.items()}


class _Shape(C.Structure):
    _fields_ = [("rank", C.c_int64), ("dims", C.POINTER(C.c_int64))]


class _Dimension(C.Structure):
    _fields_ = [("min", C.c_int64), ("max", C.c_int64)]


class _PartialShape(C.Structure):
    _fields_ = [("rank", _Dimension), ("dims", C.POINTER(_Dimension))]


class _DeviceList(C.Structure):
    _fields_ = [("names", C.POINTER(C.c_char_p)), ("size", C.c_size_t)]


# ---------- carpetas y DLL ----------


def audacity():
    """Carpeta de Audacity con el runtime de OpenVINO."""
    folder = paths.audacity()
    if not folder:
        raise RuntimeError(
            "no se encuentra Audacity con los efectos OpenVINO (variable AUDACITY_DIR). Detalle: python mastering check"
        )
    return folder


def model_path(*parts):
    """Ruta de un fichero de modelo, por ejemplo model_path("audiosr", "vocoder.xml")."""
    relative = "/".join(parts)
    path = paths.model(relative)
    if not path:
        raise RuntimeError(f"falta el modelo {relative}. Detalle: python mastering check")
    return path


def cache():
    """Carpeta de los modelos ya compilados para la GPU: compilar tarda y la segunda vez se leen de aquí. Se puede
    borrar."""
    folder = paths.ov_cache()
    os.makedirs(folder, exist_ok=True)
    return folder


def load_dll(name):
    folder = audacity()
    os.add_dll_directory(folder)
    if folder not in os.environ["PATH"]:
        # los plugins de OpenVINO buscan sus dependencias en el PATH
        os.environ["PATH"] = folder + os.pathsep + os.environ["PATH"]
    return C.CDLL(os.path.join(folder, name))


_library = None
_core = None


def lib():
    """openvino_c.dll, cargada la primera vez que hace falta."""
    global _library, _core
    if _library is None:
        _library = load_dll("openvino_c.dll")
        _library.ov_get_last_err_msg.restype = C.c_char_p
        _core = C.c_void_p()
        check_status(_library.ov_core_create(C.byref(_core)))
    return _library


def check_status(status):
    """Todas las funciones de la API devuelven 0 si van bien."""
    if status:
        message = (_library.ov_get_last_err_msg() or b"").decode(errors="replace")
        raise RuntimeError(f"OpenVINO {status}: {message[:600]}")


def devices():
    """Dispositivos disponibles: CPU, GPU, NPU..."""
    library = lib()
    found = _DeviceList()
    check_status(library.ov_core_get_available_devices(_core, C.byref(found)))
    return [found.names[i].decode() for i in range(found.size)]


def pick(device):
    """'auto' es la GPU si la hay y, si no, la CPU."""
    if device != "auto":
        return device
    return next((name for name in devices() if name.startswith("GPU")), "CPU")


# ---------- modelos ----------


class Model:
    """Modelo compilado. Las entradas y salidas se indican por posición o por nombre.

    reshape: {nombre o posición de la entrada: forma}, se aplica antes de compilar.
    weights: fichero de pesos, para los modelos que comparten uno entre varios .xml."""

    def __init__(self, xml, device="CPU", reshape=None, weights=None):
        library = lib()
        model = C.c_void_p()
        weights_file = weights.encode() if weights else None
        check_status(library.ov_core_read_model(_core, xml.encode(), weights_file, C.byref(model)))
        if reshape:
            self._reshape(model, reshape)
        self.device = device
        self._compiled = self._compile(model, device)
        self.inputs = self._port_names(model, "input")
        self.outputs = self._port_names(model, "output")
        self.shapes = self._input_shapes(model)
        library.ov_model_free(model)
        self._request = C.c_void_p()
        check_status(library.ov_compiled_model_create_infer_request(self._compiled, C.byref(self._request)))
        # arrays fijados a las entradas: OpenVINO usa su memoria, así que hay que mantenerlos vivos
        self.bound = {}

    @classmethod
    def _reshape(cls, model, shapes):
        library = lib()
        count = len(shapes)
        input_names = cls._port_names(model, "input")
        names = [input_names[key] if isinstance(key, int) else key for key in shapes]
        c_names = (C.c_char_p * count)(*[name.encode() for name in names])
        c_shapes = (_PartialShape * count)()
        for i, shape in enumerate(shapes.values()):
            dims = (C.c_int64 * len(shape))(*shape)
            check_status(library.ov_partial_shape_create_static(C.c_int64(len(shape)), dims, C.byref(c_shapes[i])))
        check_status(library.ov_model_reshape(model, c_names, c_shapes, C.c_size_t(count)))

    @staticmethod
    def _compile(model, device):
        library = lib()
        compiled = C.c_void_p()
        properties = []
        if device.startswith("GPU"):
            properties = [C.c_char_p(b"CACHE_DIR"), C.c_char_p(cache().encode())]
        check_status(
            library.ov_core_compile_model(
                _core, model, device.encode(), C.c_size_t(len(properties)), C.byref(compiled), *properties
            )
        )
        return compiled

    @staticmethod
    def _port_names(model, kind):
        """Nombres de las entradas (kind="input") o salidas ("output"). El que no tiene nombre recibe su posición."""
        library = lib()
        count = C.c_size_t()
        check_status(getattr(library, f"ov_model_{kind}s_size")(model, C.byref(count)))
        get_port = getattr(library, f"ov_model_const_{kind}_by_index")
        names = []
        for i in range(count.value):
            port = C.c_void_p()
            name = C.c_char_p()
            check_status(get_port(model, C.c_size_t(i), C.byref(port)))
            has_name = library.ov_port_get_any_name(port, C.byref(name)) == 0 and name.value
            names.append(name.value.decode() if has_name else str(i))
            library.ov_output_const_port_free(port)
        return names

    @staticmethod
    def _input_shapes(model):
        """Forma de cada entrada, o None si es dinámica."""
        library = lib()
        count = C.c_size_t()
        check_status(library.ov_model_inputs_size(model, C.byref(count)))
        shapes = []
        for i in range(count.value):
            port = C.c_void_p()
            shape = _Shape()
            check_status(library.ov_model_const_input_by_index(model, C.c_size_t(i), C.byref(port)))
            is_dynamic = library.ov_const_port_get_shape(port, C.byref(shape)) != 0
            if is_dynamic:
                shapes.append(None)
            else:
                shapes.append(tuple(shape.dims[k] for k in range(shape.rank)))
                library.ov_shape_free(C.byref(shape))
            library.ov_output_const_port_free(port)
        return shapes

    def input_index(self, name):
        return name if isinstance(name, int) else self.inputs.index(name)

    def output_index(self, name):
        return name if isinstance(name, int) else self.outputs.index(name)

    def bind(self, name, array):
        """Fija una entrada a la memoria de `array`, sin copia: escribir después en él cambia la entrada."""
        assert array.flags.c_contiguous and array.dtype in _ELEMENT_CODE
        library = lib()
        index = self.input_index(name)
        tensor = C.c_void_p()
        shape = _Shape(array.ndim, (C.c_int64 * array.ndim)(*array.shape))
        data = array.ctypes.data_as(C.c_void_p)
        element = _ELEMENT_CODE[array.dtype]
        check_status(library.ov_tensor_create_from_host_ptr(element, shape, data, C.byref(tensor)))
        check_status(library.ov_infer_request_set_input_tensor_by_index(self._request, C.c_size_t(index), tensor))
        library.ov_tensor_free(tensor)
        self.bound[index] = array

    def out(self, name, copy=True):
        """Salida de la última inferencia. Con copy=False es una vista que cambia en la siguiente."""
        library = lib()
        tensor = C.c_void_p()
        shape = _Shape()
        element = C.c_int()
        data = C.c_void_p()
        index = C.c_size_t(self.output_index(name))
        check_status(library.ov_infer_request_get_output_tensor_by_index(self._request, index, C.byref(tensor)))
        check_status(library.ov_tensor_get_shape(tensor, C.byref(shape)))
        check_status(library.ov_tensor_get_element_type(tensor, C.byref(element)))
        check_status(library.ov_tensor_data(tensor, C.byref(data)))
        dims = [shape.dims[k] for k in range(shape.rank)]
        dtype = np.dtype(_NUMPY_TYPE[element.value])
        size_in_bytes = int(np.prod(dims)) * dtype.itemsize
        array = np.frombuffer((C.c_char * size_in_bytes).from_address(data.value), dtype).reshape(dims)
        if copy:
            array = array.copy()
        library.ov_shape_free(C.byref(shape))
        library.ov_tensor_free(tensor)
        return array

    def infer(self):
        check_status(lib().ov_infer_request_infer(self._request))

    def __call__(self, *positional, **named):
        """Fija las entradas, ejecuta y devuelve la salida, o la lista de salidas si hay varias."""
        for name, value in [*enumerate(positional), *named.items()]:
            is_integer = np.issubdtype(np.asarray(value).dtype, np.integer)
            self.bind(name, np.ascontiguousarray(value, np.int64 if is_integer else np.float32))
        self.infer()
        results = [self.out(i) for i in range(len(self.outputs))]
        return results[0] if len(results) == 1 else results


def main():
    print("Audacity:", audacity())
    print("dispositivos:", " ".join(devices()))
    print("caché:", cache())
