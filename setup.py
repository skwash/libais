#!/usr/bin/env python

"""Builds the _ais C++ extension. Package metadata lives in pyproject.toml."""

import os

from setuptools import setup, Extension
from setuptools.command.build_ext import build_ext


AIS_MODULE = Extension(
  '_ais',
  sources=[os.path.join('src', 'libais', fn) for fn in (
    'ais_py.cpp',
    'ais.cpp',
    'ais_bitset.cpp',
    'ais1_2_3.cpp',  # Class A position
    'ais4_11.cpp',  # Basestation report, '=' - UTC time response
    'ais5.cpp',  # Static data report / ship name
    'ais6.cpp',  # Addressed binary message (ABM)
    'ais7_13.cpp',
    'ais8.cpp',  # Broadcast binary message (BBM)
    'ais8_1_22.cpp',  # Area notice
    'ais8_1_26.cpp',  # Environmental Sensor Report
    'ais8_200.cpp',
    'ais8_366.cpp',
    'ais8_367.cpp',
    'ais9.cpp',
    'ais10.cpp',  # :
    # 11 See 4 - ;
    'ais12.cpp',  # <
    # 13 See 7 - =
    'ais14.cpp',  # >
    'ais15.cpp',  # ?
    'ais16.cpp',  # @
    'ais17.cpp',  # A
    'ais18.cpp',  # B
    'ais19.cpp',  # C
    'ais20.cpp',  # D
    'ais21.cpp',  # E
    'ais22.cpp',  # F
    'ais23.cpp',  # G
    'ais24.cpp',  # H
    'ais25.cpp',  # I - single slot binary message
    'ais26.cpp',  # J - Multi-slot binary message with comm-state
    'ais27.cpp',  # K - Long-range position
    #  'ais28.cpp', # L - Not yet defined
    )
  ]
)


class BuildExt(build_ext):
  """Selects the C++20 flag that the active compiler understands."""

  def build_extensions(self):
    flag = '/std:c++20' if self.compiler.compiler_type == 'msvc' else '-std=c++20'
    for ext in self.extensions:
      ext.extra_compile_args = [flag]
    super().build_extensions()


setup(
  ext_modules=[AIS_MODULE],
  cmdclass={'build_ext': BuildExt},
)
