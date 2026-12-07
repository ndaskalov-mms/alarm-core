# UI Schema Workflow (Add / Remove / Disable Fields)

## Purpose
This document defines the standard process for changing the web UI in `alarm_core_arduino/data/index1.html` using the schema-driven model.

---

## Source of Truth

UI behavior is controlled in this order:

1. `alarm-core-public-defs.h` (JSON keys/tags)
2. `src/alarm-core-internal-defs.h` (limits/capacities)
3. `alarm_core_arduino/data/ui-schema.template.h` (UI schema template)
4. `generate-web-content/gen-ui-schema.ps1` (schema generator)
5. `alarm_core_arduino/data/ui-schema.json` (generated runtime schema)
6. `alarm_core_arduino/data/index1.html` (renderer/editor)

Do not hardcode new field rules in `index1.html` first. Update schema template first.

---

## Prerequisites

- Run UI in HTTP mode (not `file://`) so `fetch()` works.
- Example local server:
  - `python -m http.server 8080 --bind 127.0.0.1`
  - Open: `http://localhost:8080/index1.html`

---

## A) Add a Field

1. Edit `ui-schema.template.h` in the relevant section:
   - `zones`, `partitions`, `pgms`, `globalOptions`, `keyswitches`, `appSettings`
2. Add field metadata:
   - `label`
   - `type`: `string` | `number` | `boolean` | `enum` | `password`
   - optional constraints: `min`, `max`, `maxLength`
   - `values` for enum fields
3. Regenerate schema:
   - `pwsh -File C:\source\repos\alarm-new\alarm-core\generate-web-content\gen-ui-schema.ps1`
4. Hard refresh browser (`Ctrl+Shift+R`).
5. Verify in modal editor:
   - field appears
   - value type/validation behaves as expected

---

## B) Remove a Field

1. Remove field entry from `ui-schema.template.h`.
2. Regenerate schema.
3. Hard refresh browser.
4. Verify field no longer appears in editor.

---

## C) Disable Editing (Informational / Read-Only)

1. Keep field in schema template, add:
   - `"readonly": true`
2. Regenerate schema.
3. Hard refresh browser.
4. Verify field is visible but non-editable in modal editor.

> Current read-only behavior is implemented in `index1.html` by checking `sf?.readonly` and rendering disabled controls.

---

## D) Add / Remove Full UI Components (Sections)

### Add section
1. Add section metadata in `ui-schema.template.h`.
2. Ensure JSON data contains that section.
3. Add navigation button (`data-page=...`) in `index1.html`.
4. Add/update `collections` mapping and render path in `index1.html`.
5. Regenerate schema and hard refresh.

### Remove section
1. Remove nav button.
2. Remove mapping/render path from `index1.html`.
3. Optionally remove section from schema template.
4. Regenerate schema and hard refresh.

---

## Validation Rules

- Numeric min/max are schema-driven.
- Length constraints (`maxLength`) are schema-driven.
- Enum options are schema-driven.
- Partition-reference fields (`zPartn`, `partition`, `pFollow1..pFollow8`) use partition-name dropdown behavior in UI and are validated against existing partition IDs.

---

## Save Behavior

- Config files may auto-load via HTTP fetch.
- Save operations may still require user file-handle gesture depending on flow.
- Save button visual state (dirty vs clean) is controlled in `index1.html`.

---

## Caching Notes (Important)

If schema changes appear to have no effect:

1. Hard refresh (`Ctrl+Shift+R`), or
2. Open DevTools → Network → enable "Disable cache" → reload.

Confirm active schema in console, for example:
- `uiSchema.globalOptions.BellFail`

---

## Common Mistakes

- Editing only `index1.html` without updating schema template.
- Forgetting to regenerate `ui-schema.json`.
- Testing from `file://` (CORS blocks fetch).
- Using stale cached schema in browser.

---

## Quick Change Checklist

- [ ] Updated `ui-schema.template.h`
- [ ] Ran `gen-ui-schema.ps1`
- [ ] Served via HTTP
- [ ] Hard refreshed browser
- [ ] Verified field behavior in modal
- [ ] Verified save/validation behavior