# Sphinx configuration for the camera_lego_photo manual.
# The API reference is generated from the Doxygen XML (breathe).
# Build with:  pixi run docs

import os

project = "camera_lego_photo"
copyright = "2026, camera_lego_photo authors"
author = "camera_lego_photo authors"
release = "1.0"

extensions = [
    "breathe",          # Doxygen XML -> RST
    "sphinx_rtd_theme",
]

# Doxygen output, produced by `pixi run doxygen` (docs/Doxyfile).
breathe_projects = {
    "camera_lego_photo": os.path.join(os.path.dirname(__file__), "_doxygen", "xml"),
}
breathe_default_project = "camera_lego_photo"
breathe_default_members = ("members", "undoc-members")
# The firmware is plain C: parse headers in the C domain so that function
# pointer typedefs (button_cb_t, web_server_cbs_t) render correctly.
breathe_domain_by_extension = {"h": "c", "c": "c"}

templates_path = ["_templates"]
exclude_patterns = ["_build", "_doxygen", "Thumbs.db", ".DS_Store"]

html_theme = "sphinx_rtd_theme"
html_static_path = []

# The manual is also readable as plain RST (e.g. on GitHub).
master_doc = "index"