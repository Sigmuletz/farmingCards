# How the outlined sprites were made

This is the recipe for `assets/sprites-outlined`, to make more sprites that match.
The style comes from `style-reference.png`: pixel art with a bold dark outline, warm
colors and soft dithered shading on a plain beige background. The picture itself isn't
used as an input. The same model with similar words gives the same look.

## What you need

- [ComfyUI](https://github.com/comfyanonymous/ComfyUI). It was made with version 0.50.0.
- These files from [Comfy-Org/Krea-2](https://huggingface.co/Comfy-Org/Krea-2), in `ComfyUI/models`:

  | Folder | File |
  | --- | --- |
  | `diffusion_models` | `krea2_turbo_fp8_scaled.safetensors` |
  | `text_encoders` | `qwen3vl_4b_fp8_scaled.safetensors` |
  | `vae` | `qwen_image_vae.safetensors` |

- Python with Pillow, NumPy and SciPy, to cut out the sprites.

## Settings

| Setting | Value |
| --- | --- |
| Steps | 8 |
| CFG | 1.0, with the negative prompt zeroed out |
| Sampler and scheduler | `euler`, `simple` |
| Denoise | 1.0, from an empty image |
| LoRA | None |
| Size for one sprite | 768x768 |
| Size for a row of sprites | 1536x512 |
| Size for backgrounds | In `SCENES` in `sprites.py` |

`workflow-example.json` is the whole workflow for the bread. Drag it into ComfyUI to try it.

## The prompt

Every sprite uses this text. Only the subject changes:

> A vibrant, pixel-art styled sprite for a farming game: **one single golden brown loaf
> of bread with three cuts on the crust, lying sideways, drawn large**. Rendered with a
> clean, bold dark outline, warm saturated colors, soft dithered shading and visible
> square pixels, in the look of a cozy 16-bit farming game. Set against a completely
> flat, plain light beige background with generous empty space on all sides and nothing
> else in the picture, no ground, no shadow, absolutely no text, no letters, no numbers,
> no watermark, pure imagery only.

The fixed text is in `graph.py` and all subjects are in `sprites.py`. What worked:

- **Sprites that belong together go in one picture**, as a row from left to right: the
  5 stages of a crop, all people, all seeds, all tools. This keeps their size, face and
  colors the same. Say how many there are and describe each one in order.
- **Name the view.** Animals are "facing left, side view, full body". People and
  buildings are "front view".
- **Give simple shapes and colors**, such as "a grey roof and a big double door with
  white crosses".
- Backgrounds have their own prompt, `SCENE`, without outlines.

## Make a new sprite

Run the commands in this folder.

1. Add it to `sprites.py`: to `ONE` for a single sprite, or to `ROWS` for a row. The
   name is its path in `assets/sprites-outlined`, without `.png`. Add it **at the end**,
   because the seeds of the others come from their place. A new crop is called
   `crops/name` and needs 5 stages, like the others. For any other row, also list its
   sprites in `ROW_SPRITES`, and its folder in `make()` in `cut.py` if that isn't `items`.
2. Make a workflow with three versions of it:

   ```
   python sprites.py workflow.json 0,1,2 items/cheese
   ```

3. Run `workflow.json` in ComfyUI, by dragging it in or with comfy-mcp. The pictures
   land in `ComfyUI/output/farm_krea2/raw`. Their names end in the seed, and the
   last digit of the seed is the version.
4. Compare them:

   ```
   python contact.py contact.png 400 3 path/to/raw/items_cheese_*.png
   ```

5. Put the version you like in `picks.json`. Without a line there, it is version 0.
   If none is good, change the words or try versions 3 to 9.
6. Cut it out. This saves it in `assets/sprites-outlined`, and a preview in
   `cut-preview.png`:

   ```
   python cut.py path/to/ComfyUI/output/farm_krea2/raw items/cheese
   ```

7. Go to the main folder and update the sheet with
   `python tools/sprite_sheet.py pack --set sprites-outlined`. A new sprite also needs a line in
   `ROWS` there, and in `src/sprites.h` and `src/sprites.c`. The set in `assets/sprites`
   needs one with the same name too, or it shows a pink block after switching back.

## What `cut.py` does

1. Takes away the background: everything close to the beige of the border that touches
   the border. In crops and the sprites in `GAPS`, also the gaps you can look through.
   If a light part goes missing, take the sprite out of `GAPS`. If beige is left between
   leaves or beams, add it.
2. Splits a row at its widest gaps.
3. Finds how big the drawn squares are, usually 5 to 10 pixels, and makes each one a
   single pixel. It prints the size. If it is far outside that range and the sprite looks
   blocky, use another version. Buildings have finer squares, so they are only shrunk to half.
4. Fits it in a 128x128 picture with a transparent background:

   | Sprites | Largest size | Place |
   | --- | --- | --- |
   | Crops | 120x108, one scale for all 5 stages, and at least 36 high | On a line 8 pixels above the lower edge |
   | Harvested crops and other entries in `STAND` | 120x108 | On the same line |
   | People | 120x122, one scale for all | 3 pixels above the lower edge |
   | Seeds | 104x104 | In the middle |
   | Hoes and axes | 118x118 | In the middle |
   | All others | 120x120 | In the middle |

5. Fixes a few by hand: it removes pale shadows under crops and people, puts the ripe
   carrot halfway into the ground, and colors the iron hoe blue, because the model drew
   both hoes grey.

Backgrounds are only resized and reduced to 128 colors. The empty cards in `cards` are
copies of the ones in `assets/sprites`.
