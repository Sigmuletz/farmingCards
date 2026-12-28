"""Builds a ComfyUI graph for Krea 2 Turbo: one image per job, with the models loaded once."""
STYLE_A = ("A vibrant, pixel-art styled sprite for a farming game: {}. Rendered with a clean, bold dark outline, warm saturated colors, "
           "soft dithered shading and visible square pixels, in the look of a cozy 16-bit farming game. ")
STYLE_B = ("Set against a completely flat, plain light beige background with generous empty space on all sides and nothing else in the picture, "
           "no ground, no shadow, absolutely no text, no letters, no numbers, no watermark, pure imagery only.")

def graph(jobs, prefix):
    """jobs: (name, subject, seed, width, height)"""
    n = lambda c, title, **i: {"class_type": c, "inputs": i, "_meta": {"title": title}}
    g = {"unet": n("UNETLoader", "Load Krea 2 Turbo", unet_name="krea2_turbo_fp8_scaled.safetensors", weight_dtype="default"),
         "clip": n("CLIPLoader", "Load text encoder", clip_name="qwen3vl_4b_fp8_scaled.safetensors", type="krea2", device="default"),
         "vae": n("VAELoader", "Load VAE", vae_name="qwen_image_vae.safetensors")}
    model = ["unet", 0]
    for name, subject, seed, w, h in jobs:
        k = f"{name.replace('/', '_')}_s{seed}"
        g[k+"_p"] = n("CLIPTextEncode", f"Prompt: {k}", clip=["clip", 0], text=STYLE_A.format(subject) + STYLE_B)
        g[k+"_z"] = n("ConditioningZeroOut", f"Negative: {k}", conditioning=[k+"_p", 0])
        g[k+"_l"] = n("EmptyLatentImage", f"Size: {k}", width=w, height=h, batch_size=1)
        g[k+"_s"] = n("KSampler", f"Sample: {k}", model=model, positive=[k+"_p", 0], negative=[k+"_z", 0], latent_image=[k+"_l", 0],
                      seed=seed, steps=8, cfg=1.0, sampler_name="euler", scheduler="simple", denoise=1.0)
        g[k+"_d"] = n("VAEDecode", f"Decode: {k}", samples=[k+"_s", 0], vae=["vae", 0])
        g[k+"_o"] = n("SaveImage", f"Save: {k}", images=[k+"_d", 0], filename_prefix=f"{prefix}/{k}")
    return g
