# Tamriel Renown: pasa los textos visibles del codigo al sistema de traduccion por json.
# Cada texto queda envuelto en TR("English") / TRF("English {}", ...): la clave del json ES el texto ingles,
# asi una update del autor solo agrega claves nuevas (lo que no esta en es.json sale en ingles).
# Ademas: si "language" es "en" (por defecto) y existe Translations\<idioma del juego>.json (sLanguage), lo usa.
# Uso: python tr_patch.py <carpeta src> [en.json de salida]
import json, os, re, sys

SRC = sys.argv[1]
OUT_JSON = sys.argv[2] if len(sys.argv) > 2 else None
errors, keys = [], {}

LIT = re.compile(r'(?<![A-Za-z0-9_])"((?:[^"\\\n]|\\.)*)"')
SKIP_LINE = re.compile(r'log::|spdlog|#include|LookupForm|LookupByID<|GetModuleHandle|starts_with|/Fonts/|'
                       r'filesystem::path|DrawQuickFontButtons\(|(?:ImGui|UI)::Begin\(|BeginChild\(|BeginTable\(|BeginTabBar\(|loc\.Tr\(|'
                       r'^\s*\{ TitleId::|^\s*"[^"]*",\s*-?[\d.]+f,')
SKIP_LIT = re.compile(r'^(##|VK )')


def unescape(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)


def visible(s):
    t = re.sub(r'%[-+ #0]*\d*(?:\.\d+)?[a-zA-Z]', '', s)
    t = re.sub(r'\{[^}]*\}', '', t)
    t = t.split('##')[0]
    return re.search(r'[A-Za-z]{2,}', t) is not None


def add_key(s):
    k = unescape(s)
    keys.setdefault(k, k)


def wrap_line(line):
    if SKIP_LINE.search(line):
        return line, 0
    out, pos, n = [], 0, 0
    for m in LIT.finditer(line):
        lit = m.group(1)
        if SKIP_LIT.search(lit) or not visible(lit):
            continue
        before = line[pos:m.start()]
        fm = re.search(r'std::format\(\s*$', before)
        if fm:
            out.append(before[:fm.start()] + 'TRF(' + m.group(0))
        else:
            out.append(before + 'TR(' + m.group(0) + ')')
        pos = m.end()
        add_key(lit)
        n += 1
    out.append(line[pos:])
    return ''.join(out), n


def patch(path, line_filter=None, extra=None):
    p = os.path.join(SRC, path)
    L = open(p, encoding='utf-8').read().replace('\r\n', '\n').split('\n')
    total = 0
    for i, l in enumerate(L):
        if line_filter and not line_filter(l):
            continue
        L[i], n = wrap_line(l)
        total += n
    text = '\n'.join(L)
    if extra:
        text = extra(text)
    open(p, 'w', encoding='utf-8', newline='\n').write(text)
    return total


def use_sites(text, with_m=False):
    def per_line(fn):
        return '\n'.join(l if SKIP_LINE.search(l) else fn(l) for l in text.split('\n'))
    t = text
    t = '\n'.join(l if SKIP_LINE.search(l) else re.sub(r'(?<![\w.])def\.(name|unlockRule|flavorQuote)\b', r'TR(def.\1)', l) for l in t.split('\n'))
    t = '\n'.join(l if SKIP_LINE.search(l) else re.sub(r'kTitleCatalog\[([^\]]+)\]\.name', r'TR(kTitleCatalog[\1].name)', l) for l in t.split('\n'))
    if with_m:
        t = '\n'.join(l if SKIP_LINE.search(l) else re.sub(r'(?<![\w.])m\.name\b', 'TR(m.name)', l) for l in t.split('\n'))
    return t


loc_h = os.path.join(SRC, 'Localization.h')
loc = open(loc_h, encoding='utf-8').read().replace('\r\n', '\n')
if 'TRF(' in loc:
    print('ya aplicado')
    sys.exit(0)

# ---- textos de datos que se traducen donde se muestran (catalogo de titulos y misiones)
data = open(os.path.join(SRC, 'RenownData.h'), encoding='utf-8').read().replace('\r\n', '\n')
for m in re.finditer(r'\{ TitleId::\w+,\s*"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)"', data):
    for g in m.groups():
        add_key(g)
mgr = open(os.path.join(SRC, 'RenownManager.cpp'), encoding='utf-8').read().replace('\r\n', '\n')
nq = 0
for m in re.finditer(r'addQ\((?:[^;"]|"[^"]*\.esm")*?\),\s*"((?:[^"\\]|\\.)*)"', mgr):
    add_key(m.group(1))
    nq += 1

# ---- Localization.h: TR / TRF + idioma del juego
old_load = '''            const auto dir = GetTranslationsDir();
            LoadFileUnlocked(dir / "en.json");'''
new_load = '''            const auto dir = GetTranslationsDir();
            if (_activeLanguage == "en") {
                // language "en" (the default): if a translation for the game's own language is installed, use it
                if (auto* s = RE::GetINISetting("sLanguage:General"); s && s->GetType() == RE::Setting::Type::kString && s->GetString()) {
                    std::string game = s->GetString();
                    std::transform(game.begin(), game.end(), game.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
                    static const std::unordered_map<std::string, std::string> kGameLang = {
                        { "SPANISH", "es" }, { "FRENCH", "fr" }, { "GERMAN", "de" }, { "ITALIAN", "it" }, { "POLISH", "pl" },
                        { "RUSSIAN", "ru" }, { "JAPANESE", "ja" }, { "CHINESE", "zh_CN" }, { "PORTUGUESE", "pt_BR" }, { "BRAZILIAN", "pt_BR" }
                    };
                    std::error_code ec;
                    if (auto it = kGameLang.find(game); it != kGameLang.end() && std::filesystem::exists(dir / (it->second + ".json"), ec)) {
                        _activeLanguage = it->second;
                    }
                }
            }
            LoadFileUnlocked(dir / "en.json");'''
old_tail = '''        mutable std::mutex                           _mutex;
        std::string                                  _activeLanguage{ "en" };
        std::unordered_map<std::string, std::string> _strings;
    };
}'''
new_tail = '''        mutable std::mutex                           _mutex;
        std::string                                  _activeLanguage{ "en" };
        std::unordered_map<std::string, std::string> _strings;
    };

    // The English text is the key: Translations\\<lang>.json maps "English" -> "translation".
    inline const char* TR(const char* a_en)
    {
        return Localization::GetSingleton().Tr(a_en, a_en);
    }

    // std::format with a translated pattern; a broken translation falls back to the English one.
    template <class... Args>
    std::string TRF(const char* a_en, Args&&... a_args)
    {
        try {
            return std::vformat(TR(a_en), std::make_format_args(a_args...));
        } catch (const std::exception&) {
            try {
                return std::vformat(a_en, std::make_format_args(a_args...));
            } catch (const std::exception&) {
                return a_en;
            }
        }
    }
}'''
for o, nw, what in ((old_load, new_load, 'Load'), (old_tail, new_tail, 'final de Localization')):
    if o not in loc:
        errors.append('Localization.h: no encontre ' + what)
    loc = loc.replace(o, nw)
open(loc_h, 'w', encoding='utf-8', newline='\n').write(loc)

# ---- RenownData.h: nombres de comarcas, capitales, rangos y arquetipos
def data_extra(t):
    n = 0
    for fn in ('GetHoldName', 'GetHoldCapital', 'GetHoldRankName', 'GetArchetypeName', 'GetArchetypeDesc'):
        o = 'inline constexpr const char* %s(' % fn
        if o in t:
            t = t.replace(o, 'inline const char* %s(' % fn)
            n += 1
    if n != 5:
        errors.append('RenownData.h: %d de 5 funciones de nombres' % n)
    if '#include "Localization.h"' not in t:
        t = t.replace('#pragma once\n', '#pragma once\n\n#include "Localization.h"\n', 1)
    return t
n_data = patch('RenownData.h', lambda l: 'return "' in l, data_extra)

# ---- Config.cpp: nombres de teclas
n_cfg = patch('Config.cpp', lambda l: re.search(r'case VK_\w+:\s*return "|a_vk == 0u\) return "', l) is not None,
              lambda t: t.replace('#include "Config.h"\n', '#include "Config.h"\n#include "Localization.h"\n', 1))

# ---- SmfUiBridge.h (1.2.0+): rotulo "Font:" de los botones 1x/1.5x/2x
smf_h = os.path.join(SRC, 'SmfUiBridge.h')
if os.path.exists(smf_h):
    smf = open(smf_h, encoding='utf-8').read()
    o = 'TextDisabled("Font:");'
    if o in smf:
        smf = smf.replace(o, 'TextDisabled("%s", TamrielRenown::TR("Font:"));', 1)
        smf = smf.replace('#include <functional>\n', '#include <functional>\n\n#include "Localization.h"\n', 1)
        if '#include "Localization.h"' not in smf:
            smf = smf.replace('#include <functional>\r\n', '#include <functional>\r\n\r\n#include "Localization.h"\r\n', 1)
        if '#include "Localization.h"' not in smf:
            errors.append('SmfUiBridge.h: no pude agregar el include')
        open(smf_h, 'w', encoding='utf-8', newline='').write(smf)
        add_key('Font:')
    else:
        errors.append('SmfUiBridge.h: no encontre TextDisabled("Font:")')

# ---- interfaz y avisos
ui_orig = open(os.path.join(SRC, 'RenownUI.cpp'), encoding='utf-8').read().replace('\r\n', '\n')
n_ui = patch('RenownUI.cpp', None, lambda t: use_sites(t))
n_mgr = patch('RenownManager.cpp', None, lambda t: use_sites(t, True))

for f, n, mn in (('RenownData.h', n_data, 40), ('Config.cpp', n_cfg, 8), ('RenownUI.cpp', n_ui, 80), ('RenownManager.cpp', n_mgr, 50)):
    if n < mn:
        errors.append('%s: solo %d textos (esperaba %d o mas)' % (f, n, mn))
if nq < 20:
    errors.append('misiones: solo %d nombres' % nq)

if OUT_JSON:
    obj = {'_comment': 'Tamriel Renown - English texts. Every key is the English text itself: copy this file to <lang>.json '
                       '(es.json, de.json...) and translate the values. Keep {} and %d/%s/%.0f in the same order. '
                       'With "language": "en" the plugin uses the file of the game language (sLanguage) when it exists.'}
    for m in re.finditer(r'loc\.Tr\("([\w.]+)", "((?:[^"\\]|\\.)*)"\)', ui_orig):
        obj[m.group(1)] = unescape(m.group(2))
    obj.update(keys)
    json.dump(obj, open(OUT_JSON, 'w', encoding='utf-8', newline='\n'), ensure_ascii=False, indent=2)

print('aplicado: datos %d, teclas %d, interfaz %d, avisos %d, titulos/misiones %d, claves %d' % (n_data, n_cfg, n_ui, n_mgr, nq, len(keys)))
if errors:
    print('ERRORES:')
    for e in errors:
        print('  ', e)
    sys.exit(1)
