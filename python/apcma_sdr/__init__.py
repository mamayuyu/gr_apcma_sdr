#
# Copyright 2008,2009 Free Software Foundation, Inc.
#
# SPDX-License-Identifier: GPL-3.0-or-later
#

# The presence of this file turns this directory into a Python package

'''
This is the GNU Radio APCMA_SDR module. Place your Python package
description here (python/__init__.py).
'''
import os

# NOTE: Auto-added header — short description and sibling-file summary.
# What this module does: package initializer for the apcma_sdr Python package.
# Sibling files in the same directory: (see subpackage "bindings/")
# - bindings/header_utils.py
# - bindings/bind_oot_file.py
# Differences: this file sets up the package namespace; sibling files implement specific helper utilities.

# import pybind11 generated symbols into the apcma_sdr namespace
try:
    # this might fail if the module is python-only
    from .apcma_sdr_python import *
except ModuleNotFoundError:
    pass

# import any pure python here
#

# このファイルについて: python/apcma_sdr/__init__.py
# 何をするプログラムか:
# パッケージ初期化子。apcma_sdr パッケージの名前空間を設定し、生成されたシンボルをインポートします。
# 注意: パッケージ初期化のみでプログラム本体は変更しません。
