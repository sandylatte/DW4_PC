#!/usr/bin/env bash
# Rebuilds the sharper menu pictures in ./pack from the user's own disc export. Personal use only: never share export/ or pack/.
set -euo pipefail
scripts="$(dirname "$(readlink -f "$0")")"
R="$(dirname "$scripts")"
W="$(realpath "${1:?Pass a working folder outside the repository}")"
P="$W/venv/bin/python"
"$P" -I "$R/classify.py" --export "$W/export" --out "$W/classes_all.tsv"
awk -F'\t' -v OFS='\t' 'NR==1{for(i=1;i<=NF;i++)h[$i]=i;print;next}
  $h["class"]~/^(font|ui|title|loading|portrait)$/{
    if($h["class"]=="portrait"){$h["model"]=$h["variants"]="ultrasharp_v2";$h["alt"]="-";$h["curate"]=0} print}' "$W/classes_all.tsv" > "$W/menus.tsv"
for v in pathb ultrasharp_v2; do
  nice "$P" -I "$R/upscale.py" --variant $v --export "$W/export" --selection "$W/menus.tsv" --models "$W/models" --out "$W/up" --tile 128 --resume
done
nice "$P" -I "$R/finalize.py" --export "$W/export" --classes "$W/menus.tsv" --up "$W/up" --out "$W/out"
# The pack: the finished pictures under the names the game looks for, with the letters redrawn.
F=font00.png_512x512_faccbeda501eefc1.png
mkdir "$W/pack"
awk -F'\t' 'NR==1{for(i=1;i<=NF;i++)h[$i]=i;next}{print $h["hash"]"\t"$h["file"]}' "$W/menus.tsv" | while IFS=$'\t' read -r hash file; do cp "$W/out/master4x/$hash.png" "$W/pack/$file"; done
"$P" -I "$scripts/redraw_font.py" "$W/export/textures/$F" "$W/export/atlas/faccbeda501eefc1.tsv" "$W/out/master4x/faccbeda501eefc1.png" "$W/pack/$F" /usr/share/fonts/google-noto/NotoSans-CondensedThin.ttf
echo "pack: $(ls "$W/pack" | wc -l) pictures"
