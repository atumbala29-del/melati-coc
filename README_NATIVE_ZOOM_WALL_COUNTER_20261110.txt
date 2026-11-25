Melati Developer Offline — MEmu Native Zoom + Wall Count Fix (10 November 2026)

1) Zoom Out is always invoked by MEmu's memuc.exe zoomout -i <instance>.
   Saved ADB_PINCH configs are migrated to MEMU; both battle entrypoints ignore old pinch config.
   No custom X/Y point is possible with MEmu native zoom.
2) Tools > Automation > Zoom Out now exposes automatic zoom, steps, delay between
   movements, delay after completion, and reset defaults. Unsupported ADB pinch
   position/radius controls and screenshot selector are not shown.
3) Dashboard's Wall counter is a single persistent total for the active profile.
   It no longer shows session / profile. Session count remains in tooltip.
4) Existing wall totals, settings, and profiles are not reset by this patch.
5) This full-source ZIP excludes the data directory and requires a Windows Qt6
   developer build. No MEmu integration validation was possible here.
