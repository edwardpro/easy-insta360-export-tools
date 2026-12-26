#!/usr/bin/env python3
"""Fill translations/app_*.ts from the dictionaries below (run after lupdate)."""
import xml.etree.ElementTree as ET
import os

D = {
"Source:": ("来源：", "來源：", "Source :", "ソース："),
"(none)": ("（无）", "（無）", "(aucune)", "（なし）"),
"Open Folder…": ("打开文件夹…", "開啟資料夾…", "Ouvrir un dossier…", "フォルダを開く…"),
"Toggle theme": ("切换主题", "切換主題", "Changer de thème", "テーマ切替"),
"System": ("跟随系统", "跟隨系統", "Système", "システム"),
"Settings": ("设置", "設定", "Réglages", "設定"),
"Cancel": ("取消", "取消", "Annuler", "キャンセル"),
"%1 segments": ("%1 段", "%1 段", "%1 segments", "%1 セグメント"),
"missing segments": ("缺段", "缺段", "segments manquants", "セグメント欠落"),
"preview only": ("仅可预览", "僅可預覽", "aperçu seul", "プレビューのみ"),
"no proxy": ("无代理文件", "無代理檔", "pas de proxy", "プロキシなし"),
"Insert an Insta360 SD card\nor open a folder": ("插入 Insta360 SD 卡\n或打开文件夹", "插入 Insta360 SD 卡\n或開啟資料夾", "Insérez une carte SD Insta360\nou ouvrez un dossier", "Insta360 の SD カードを挿入\nまたはフォルダを開く"),
"Select a video on the left to preview": ("在左侧选择视频开始预览", "在左側選擇影片開始預覽", "Sélectionnez une vidéo à gauche pour la prévisualiser", "左の動画を選択してプレビュー"),
"Speed": ("倍速", "倍速", "Vitesse", "速度"),
"Mark In [I]": ("标记开始 [I]", "標記開始 [I]", "Début [I]", "開始マーク [I]"),
"Mark Out [O]": ("标记结束 [O]", "標記結束 [O]", "Fin [O]", "終了マーク [O]"),
"Clear marks": ("清除标记", "清除標記", "Effacer les marques", "マークをクリア"),
"Export ⬆": ("导出 ⬆", "匯出 ⬆", "Exporter ⬆", "エクスポート ⬆"),
"Export Clip": ("导出片段", "匯出片段", "Exporter l'extrait", "クリップをエクスポート"),
"Selection: %1 → %2   (%3 s)": ("选段：%1 → %2（%3 秒）", "選段：%1 → %2（%3 秒）", "Sélection : %1 → %2 (%3 s)", "選択範囲：%1 → %2（%3 秒）"),
"Folder": ("保存目录", "儲存目錄", "Dossier", "フォルダ"),
"Browse…": ("浏览…", "瀏覽…", "Parcourir…", "参照…"),
"File name": ("文件名", "檔名", "Nom du fichier", "ファイル名"),
"Resolution": ("分辨率", "解析度", "Résolution", "解像度"),
"Actual frame rate: %1 fps — export keeps the source frame rate": ("当前视频实际帧率：%1 fps —— 导出保持源帧率", "目前影片實際幀率：%1 fps —— 匯出保持來源幀率", "Fréquence réelle : %1 ips — l'export conserve la fréquence source", "実際のフレームレート：%1 fps — 書き出しはソースのレートを維持"),
"Source resolution = lossless stream copy; cut points snap to keyframes (a few seconds of deviation may show).": ("源分辨率 = 无损流拷贝；切点对齐关键帧（可能有几秒偏差）。", "來源解析度 = 無損串流拷貝；切點對齊關鍵幀（可能有幾秒偏差）。", "Résolution source = copie sans perte ; les coupes s'alignent sur les images clés (écart possible de quelques secondes).", "ソース解像度＝ロスレスコピー；カット点はキーフレームに揃います（数秒のずれが生じる場合があります）。"),
"Theme": ("主题", "主題", "Thème", "テーマ"),
"Language": ("语言", "語言", "Langue", "言語"),
"Follow system": ("跟随系统", "跟隨系統", "Suivre le système", "システムに従う"),
"Light": ("浅色", "淺色", "Clair", "ライト"),
"Dark": ("深色", "深色", "Sombre", "ダーク"),
"Group gap threshold (s)": ("分组间隔阈值（秒）", "分組間隔閾值（秒）", "Seuil d'écart entre groupes (s)", "グループ間隔しきい値（秒）"),
"Fallback only: segments farther apart than this start a new video group. Internal camera markers take priority.": ("仅作兜底：间隔超过此值的分片归为新视频组。相机内部标记优先。", "僅作兜底：間隔超過此值的分片歸為新影片組。相機內部標記優先。", "Repli uniquement : au-delà de cet écart, un nouveau groupe est créé. Les marqueurs internes de la caméra sont prioritaires.", "フォールバックのみ：この間隔を超えるセグメントは新しいグループになります。カメラ内部マーカーが優先されます。"),
"Mute audio at ≥4x speed": ("≥4x 倍速时静音", "≥4x 倍速時靜音", "Couper le son à ≥4x", "4倍以上の速度でミュート"),
"Shortcuts: Space play/pause · I/O mark in/out · ←/→ ±5s · 1/2/4/6/8/9/0 speed (9=15x, 0=20x) · Esc clear marks": ("快捷键：空格 播放/暂停 · I/O 标记起止 · ←/→ ±5秒 · 1/2/4/6/8/9/0 倍速（9=15x，0=20x）· Esc 清除标记", "快捷鍵：空格 播放/暫停 · I/O 標記起止 · ←/→ ±5秒 · 1/2/4/6/8/9/0 倍速（9=15x，0=20x）· Esc 清除標記", "Raccourcis : Espace lecture/pause · I/O début/fin · ←/→ ±5 s · 1/2/4/6/8/9/0 vitesse (9=15x, 0=20x) · Échap effacer", "ショートカット：Space 再生/一時停止 · I/O 開始/終了 · ←/→ ±5秒 · 1/2/4/6/8/9/0 速度（9=15x、0=20x）· Esc マーク解除"),
"Source (%1p)": ("源 (%1p)", "來源 (%1p)", "Source (%1p)", "ソース (%1p)"),
"An export is already running": ("已有导出任务在进行", "已有匯出任務在進行", "Un export est déjà en cours", "エクスポートが実行中です"),
"Invalid selection": ("选段无效", "選段無效", "Sélection invalide", "選択範囲が無効です"),
"ffmpeg not found": ("未找到 ffmpeg", "未找到 ffmpeg", "ffmpeg introuvable", "ffmpeg が見つかりません"),
"Original VID files missing for this recording": ("该录制的原始 VID 文件缺失", "該錄製的原始 VID 檔缺失", "Fichiers VID originaux manquants pour cet enregistrement", "この録画の元の VID ファイルがありません"),
"Cannot create temp directory": ("无法创建临时目录", "無法建立暫存目錄", "Impossible de créer le dossier temporaire", "一時フォルダを作成できません"),
"Selection contains no media": ("选段内没有媒体内容", "選段內沒有媒體內容", "La sélection ne contient aucun média", "選択範囲にメディアがありません"),
"Exporting…": ("导出中…", "匯出中…", "Export en cours…", "エクスポート中…"),
"ffmpeg failed (part %1)": ("ffmpeg 失败（第 %1 段）", "ffmpeg 失敗（第 %1 段）", "Échec ffmpeg (partie %1)", "ffmpeg 失敗（パート %1）"),
"Merging…": ("合并中…", "合併中…", "Fusion…", "結合中…"),
"Cannot write concat list": ("无法写入合并列表", "無法寫入合併清單", "Impossible d'écrire la liste de concaténation", "結合リストを書き込めません"),
"ffmpeg failed (merge)": ("ffmpeg 失败（合并）", "ffmpeg 失敗（合併）", "Échec ffmpeg (fusion)", "ffmpeg 失敗（結合）"),
"Cannot move result to target directory": ("无法将结果移动到目标目录", "無法將結果移動到目標目錄", "Impossible de déplacer le résultat vers le dossier cible", "結果を保存先フォルダへ移動できません"),
"Done": ("完成", "完成", "Terminé", "完了"),
"Cancelled": ("已取消", "已取消", "Annulé", "キャンセル済み"),
"Advanced ▾": ("高级选项 ▾", "進階選項 ▾", "Avancé ▾", "詳細 ▾"),
"Advanced ▸": ("高级选项 ▸", "進階選項 ▸", "Avancé ▸", "詳細 ▸"),
"Quality": ("质量", "品質", "Qualité", "品質"),
"High": ("高", "高", "Haute", "高"),
"Default": ("默认", "預設", "Par défaut", "標準"),
"Low": ("低", "低", "Basse", "低"),
"Copy audio stream without re-encoding": ("直接拷贝音频流（不重编码）", "直接拷貝音訊串流（不重新編碼）", "Copier le flux audio sans réencodage", "音声ストリームを再エンコードせずコピー"),
"Delete original files…": ("删除原始文件…", "刪除原始檔案…", "Supprimer les fichiers originaux…", "元ファイルを削除…"),
"Delete original files": ("删除原始文件", "刪除原始檔案", "Supprimer les fichiers originaux", "元ファイルを削除"),
"Recording %1 · %2 segments · %3 files · %4": ("录制 %1 · %2 段 · %3 个文件 · %4", "錄製 %1 · %2 段 · %3 個檔案 · %4", "Enregistrement %1 · %2 segments · %3 fichiers · %4", "録画 %1 · %2 セグメント · %3 ファイル · %4"),
"This permanently deletes the VID originals and LRV proxies of this recording from the card. This cannot be undone.": ("此操作将从卡上永久删除该录制的 VID 原片与 LRV 代理文件，不可恢复。", "此操作將從卡上永久刪除該錄製的 VID 原片與 LRV 代理檔，無法復原。", "Cette action supprime définitivement les originaux VID et les proxys LRV de cet enregistrement de la carte. Irréversible.", "この録画の VID 原本と LRV プロキシをカードから完全に削除します。元に戻せません。"),
"Delete permanently": ("永久删除", "永久刪除", "Supprimer définitivement", "完全に削除"),
"Export in progress — try again after it finishes": ("导出进行中——请完成后再试", "匯出進行中——請完成後再試", "Export en cours — réessayez une fois terminé", "エクスポート中です — 完了後に再試行してください"),
"Recording not found": ("未找到该录制", "未找到該錄製", "Enregistrement introuvable", "録画が見つかりません"),
"Failed to delete: %1": ("删除失败：%1", "刪除失敗：%1", "Échec de la suppression : %1", "削除に失敗：%1"),
"Deleted %1 files": ("已删除 %1 个文件", "已刪除 %1 個檔案", "%1 fichiers supprimés", "%1 ファイルを削除しました"),
"Exported: %1": ("已导出：%1", "已匯出：%1", "Exporté : %1", "エクスポート完了：%1"),
"Export failed: %1": ("导出失败：%1", "匯出失敗：%1", "Échec de l'export : %1", "エクスポート失敗：%1"),
"Tasks": ("任务", "任務", "Tâches", "タスク"),
"Tasks (%1)": ("任务（%1）", "任務（%1）", "Tâches (%1)", "タスク（%1）"),
"(%1 active)": ("（%1 进行中）", "（%1 進行中）", "(%1 actives)", "（%1 実行中）"),
"Queued": ("排队中", "排隊中", "En attente", "待機中"),
"Running": ("进行中", "進行中", "En cours", "実行中"),
"Done": ("完成", "完成", "Terminé", "完了"),
"Failed": ("失败", "失敗", "Échoué", "失敗"),
"Cancelled": ("已取消", "已取消", "Annulé", "キャンセル済み"),
"No tasks yet": ("暂无任务", "暫無任務", "Aucune tâche", "タスクはありません"),
"Task history is kept for this session only.": ("任务历史仅保留在本次运行期间，重启后清空。", "任務歷史僅保留在本次執行期間，重啟後清空。", "L'historique des tâches n'est conservé que pour cette session.", "タスク履歴は本次起動中のみ保持され、再起動で消去されます。"),
"%1 files": ("%1 个文件", "%1 個檔案", "%1 fichiers", "%1 ファイル"),
"Removed %1 files": ("已删除 %1 个文件", "已刪除 %1 個檔案", "%1 fichiers supprimés", "%1 ファイルを削除しました"),
"Library not available": ("素材库不可用", "素材庫不可用", "Bibliothèque indisponible", "ライブラリが利用できません"),
"Card storage: used / total": ("卡存储：已用 / 总容量", "卡儲存：已用 / 總容量", "Stockage de la carte : utilisé / total", "カード容量：使用済み / 全体"),
}

here = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "translations")
langs = ["en", "fr", "zh_CN", "ja", "zh_TW"]
col = {"en": None, "fr": 1, "zh_CN": 0, "ja": 3, "zh_TW": 2}
missing = set()
for lang in langs:
    p = os.path.join(here, f"app_{lang}.ts")
    tree = ET.parse(p)
    for msg in tree.getroot().iter("message"):
        src = msg.find("source").text or ""
        tr = msg.find("translation")
        if src in D:
            tr.text = src if col[lang] is None else D[src][col[lang]]
            tr.attrib.pop("type", None)
        else:
            missing.add(src)
            tr.text = src
            tr.attrib.pop("type", None)
    tree.write(p, encoding="utf-8", xml_declaration=True)
print("filled", len(langs), "languages; unmapped:", missing if missing else "none")