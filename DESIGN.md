---
name: VSAFT3
description: Calm, flat, hairline-ruled Qt desktop chrome around a 3D groundwater model viewport.
colors:
  accent-blue: "#2563eb"
  accent-blue-deep: "#1d4ed8"
  accent-ink: "#1746a2"
  accent-tint: "#e8eefc"
  accent-tint-strong: "#d6e2fb"
  accent-outline-soft: "#9db8f2"
  canvas: "#f4f6f9"
  surface: "#ffffff"
  surface-stripe: "#f7f9fc"
  header-fill: "#eef1f5"
  hairline: "#d5dbe3"
  hairline-control: "#c3cbd6"
  ink: "#1f2933"
  ink-section: "#334155"
  ink-muted: "#475569"
  ink-disabled: "#59697e"
  error-red: "#b42318"
typography:
  body:
    fontFamily: "Segoe UI"
    fontSize: "9pt"
    fontWeight: 400
  label-strong:
    fontFamily: "Segoe UI"
    fontSize: "9pt"
    fontWeight: 600
  title-accent:
    fontFamily: "Segoe UI"
    fontSize: "12pt"
    fontWeight: 700
  range-text:
    fontFamily: "Segoe UI"
    fontSize: "10pt"
    fontWeight: 400
rounded:
  sm: "4px"
  md: "6px"
  lg: "10px"
spacing:
  xs: "2px"
  sm: "4px"
  md: "8px"
  lg: "14px"
components:
  button:
    backgroundColor: "{colors.surface}"
    textColor: "{colors.ink}"
    rounded: "{rounded.md}"
    padding: "1px 6px"
    height: "18px"
  button-primary:
    backgroundColor: "{colors.surface}"
    textColor: "{colors.accent-ink}"
    rounded: "{rounded.md}"
    padding: "1px 6px"
  button-primary-hover:
    backgroundColor: "{colors.accent-tint}"
  input:
    backgroundColor: "{colors.surface}"
    textColor: "{colors.ink}"
    rounded: "{rounded.md}"
    padding: "1px 4px"
    height: "18px"
  tab-selected:
    textColor: "{colors.accent-blue}"
    padding: "6px 14px"
  table-header:
    backgroundColor: "{colors.header-fill}"
    textColor: "{colors.ink}"
    padding: "5px 8px"
---

# Design System: VSAFT3

## Overview

**Creative North Star: "The Lab Notebook"**

VSAFT3 is a Windows Qt desktop tool that graduate students use to build and run 3D groundwater models. The chrome should feel like a well-kept notebook: pale paper-like surfaces, hairline rules instead of boxes, and one quiet blue that marks what is selected or what to do next. The 3D viewport is the subject; the panels around it stay calm so the model is read first.

The mood is calm, precise and unfussy. Structure comes from 1px rules, spacing and a small set of roles, not from fills or depth. The default light theme is the reference. The `dark` and `blue` themes are secondary and must follow the same roles.

Visually rejected: gradients, glossy buttons, heavy boxes and shadows, and decorative colour.

**Key Characteristics:**
- Flat: no shadows; separation by hairline borders and tonal steps.
- One accent blue, used for focus, selection and the primary action.
- Selection is tinted and outlined; solid blue fills are rare.
- Compact density (9pt text, 18px control height) for panels full of numeric inputs.
- Roles (`role` property in QSS) carry meaning; widgets are never styled one-off.

## Colors

A cool grey-blue neutral ramp with a single saturated blue accent and one error red.

### Primary
- **Notebook Blue** (#2563eb): focus borders, selected menu items, selected tab underline, radio dot, spin and combo selection.
- **Deep Notebook Blue** (#1d4ed8): hover text on tabs and menu-bar items.
- **Primary Ink Blue** (#1746a2): text of primary and action buttons.

### Neutral
- **Paper Canvas** (#f4f6f9): window, dialog and sidebar background.
- **White Page** (#ffffff): menus, toolbars, inputs, tables and buttons.
- **Faint Stripe** (#f7f9fc): alternate table rows.
- **Header Grey** (#eef1f5): table header sections.
- **Hairline** (#d5dbe3): panel, menu and table borders. **Control Hairline** (#c3cbd6) borders inputs and buttons.
- **Ink** (#1f2933): body text. **Section Ink** (#334155) for group titles, **Muted Ink** (#475569) for hints, **Disabled Ink** (#59697e).
- **Hover Tint** (#eef3fe on buttons, #e8eefc on tool buttons and menus), **Pressed Tint** (#d6e2fb) and **Soft Blue Outline** (#9db8f2): hover and pressed states. **Checked Tint** (#d6e4ff) with a Notebook Blue outline marks every checked state, including checkbox indicators (Primary Ink Blue tick) and table selection.

### Named Rules
**The One Blue Rule.** Blue marks focus, selection and the primary action only. Do not use it for decoration.

**The Tint, Not Fill Rule.** Selected and checked states use a pale blue tint with a blue outline; solid blue is reserved for menu selection and text selection.

## Typography

**Body / Label Font:** Segoe UI, set globally at 9pt. It is the native Windows UI face and reads well at small sizes.

### Hierarchy
- **Body** (400, 9pt): all fields, labels and table cells.
- **Label Strong** (600, 9pt): group titles, table headers, checked toggles, selected tabs.
- **Range Text** (400, 10pt): valid-range hints beside inputs.
- **Accent Title** (700, 12pt, Notebook Blue): rare panel titles.
- **Hint** (italic, Muted Ink): explanatory text under controls.

The About dialog uses Arial over a background image and is outside this system.

## Layout

Panels are a sidebar of collapsible sections beside the 3D viewport, with a menu bar and toolbar above and a status bar below. The viewport's dark background (set in code, `VTKView`) is the one deliberate exception to the palette: it is the model's stage, not chrome. Sidebar sections share one 20px chevron gutter on the left so headings, actions and fields align. Control height is 18px minimum; table rows in sidebar tables are 24px with a 21px header. Spacing steps are 2, 4, 8 and 14px; menus pad items 6px by 24px. Scrollbars are thin (8px) and transparent.

## Elevation & Depth

No shadows. Depth comes from tonal steps (canvas, white page, header grey) and 1px hairlines. Tooltips (#1f2933 on white text) and the picking hint (rgba(31, 41, 51, 224) with a 3px light-blue left rule) are the only dark overlays.

## Shapes

Corners are gently rounded: 6px on buttons, inputs, tool buttons, panes and tables; 4px on menu items, checkboxes and scrollbar handles; 10px on the empty-state label. Group boxes are not boxed: a top hairline and a title only. Radio buttons are circles. Borders are always 1px; tabs use a 2px bottom rule.

## Components

### Buttons
Quiet and outlined. A default button is a white pill-corner (6px) rectangle with a Control Hairline border and 18px minimum height. Hover turns the border blue and fills Hover Tint. Pressed uses Pressed Tint; checked uses Checked Tint with a Notebook Blue outline. Focus switches the border to Notebook Blue. Disabled uses #f1f3f6 with Disabled Ink.
- **Primary / action** (`role="primary"`, `"action"`): white fill, Primary Border (#6f93d8), Primary Ink Blue 600 text. It stays outlined rather than solid.
- **Quiet** (`role="quiet"`): transparent, muted text, grey hover.
- **Pick mode / view mode** (`role="pickMode"`, `"viewMode"`): checked state is a tint (#d6e4ff) with a blue outline and bold Primary Ink Blue text.
- **Sidebar action** (`role="sidebarAction"`): flat, left-aligned, bold, top hairline.

### Inputs
Text, spin and combo boxes are white with a Control Hairline border, 6px radius and 1px 4px padding. Focus turns the border Notebook Blue. Disabled uses #eef2f6 fill and #59697e text. Spin buttons are 18px light-grey strips with chevron icons.

### Navigation
Menu bar and menus are white with a hairline edge; selected menu items are solid blue with white text. Tabs are text-only with a 2px blue underline on the selected tab. Toolbar uses 24px icons in 6px-radius tool buttons with the same tint hover.

### Tables and Lists
White with Faint Stripe alternate rows, hairline grid, 6px radius, and a Header Grey header with 600 weight. Selection is Checked Tint with dark text. Colour swatches are 3px-radius icons with a #555 outline.

### Group Boxes and Sidebar Sections
Collapsible: a chevron indicator (down when open, right when closed), a top hairline and a 600 Section Ink title on the canvas colour.

### Dialogs

Open every dialog through `DialogSizing::rememberSize()` with a preferred size. It clamps to 90% of the screen and saves the size on close. Short forms call `adjustSize()` so their content sets the size. Keep minimum widths at 640 px or less, and do not use fixed-size windows. The About dialog is the one exception: its water photo is scaled to a fixed 800x520 frame.

### Messages
Errors use #b42318 text (`role="error"`). Valid-range confirmation uses green (#060, `role="rangeTextOk"`).

## Do's and Don'ts

### Do:
- **Do** style new widgets through `role` properties set with `Theme::setRole()`, and add the rule to every theme file.
- **Do** keep Segoe UI at 9pt and 18px control height so numeric panels stay compact.
- **Do** mark selected and checked states with the tint plus blue outline (#d6e4ff and #2563eb).
- **Do** separate sections with a 1px hairline (#d5dbe3 or #bcc7d6) rather than a box.
- **Do** keep the 20px sidebar gutter for headings, actions and chevrons.

### Don't:
- **Don't** add shadows, gradients or glossy fills.
- **Don't** use solid blue fills for buttons or toggles.
- **Don't** hard-code colours in C++ for chrome; use the QSS roles.
- **Don't** introduce a second accent colour.
- **Don't** use raw hex such as #f0f0f0, #ccc or #0000ff for new roles; draw from the palette above. The `dark` and `blue` themes keep their own neutral ramps; their `iconInk*` roles match each theme's text and checked-tint colours rather than this palette.
