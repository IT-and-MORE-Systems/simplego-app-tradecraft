# Translations

The emergency phrases (section 7) are 15 phrases in 30 languages: help, doctor, ambulance, police, fire, hospital, lost, hurt, allergic, medicine, water, danger, someone, understand, thanks. They are in `data/phrases.json`.

**None of them has been checked by a native speaker.** The phrases were written by us from our own knowledge and cross-checked against public phrasebooks and official pages (listed below). English is the base text; every other language is a translation of it. The check status is a field of every language in the data file (`native_speaker_checked`), and the App shows it on the screen.

## Rules

- The App never shows an unchecked translation as verified. A language is shown as "Not yet checked by a native speaker" until its entry in `data/phrases.json` says otherwise.
- The status changes only with a named reviewer and a date recorded in `data/phrases.json`. A pull request that sets `native_speaker_checked` without them is not accepted. The phrase test currently expects that no language is marked as checked, so it is updated together with the status.
- A script that has no font in the build is shown with a note ("This script is not available yet") instead of empty boxes.
- Our confidence (high, medium, low) is our own estimate of how standard the wording is. It is not a check and does not change the status.
- The phrases are a way to point at what you need in an emergency. They do not replace a call to an emergency service or an interpreter.

## Status

| Code | Language | Script | Direction | Our confidence | Checked by a native speaker | Cross-checked with |
|---|---|---|---|---|---|---|
| en | English | Latin | LTR | high | no | base text, none |
| es | Spanish | Latin | LTR | high | no | Wikivoyage Spanish phrasebook; Lingoda, health emergency in Spanish |
| fr | French | Latin | LTR | high | no | Wikivoyage French phrasebook; Cursa, requesting help or emergency assistance in French |
| de | German | Latin | LTR | high | no | Wikivoyage German phrasebook; Lingoda, health emergency in German; Rocket Languages, German emergency words |
| it | Italian | Latin | LTR | high | no | Wikivoyage Italian phrasebook; Dummies, getting help for emergencies in Italian; Talkpal, Italian phrases for healthcare and emergencies |
| pt | Portuguese | Latin | LTR | medium | no | Wikivoyage Portuguese phrasebook; Omniglot useful Portuguese phrases; Sygic/Wikivoyage Portuguese phrasebook |
| tr | Turkish | Latin | LTR | high | no | Wikivoyage Turkish phrasebook; Ling Turkish emergency phrases; TurkishClass101 emergency lesson |
| ru | Russian | Cyrillic | LTR | high | no | Wikivoyage Russian phrasebook; RussianPod101 medical assistance lesson; Dummies, how to ask for medical help in Russian |
| ar | Arabic | Arabic | RTL | medium | no | KSA Expats Arabic phrases; Talkpal healthcare and medical phrases in Arabic; ArabicPod101 10 phrases to help you in an emergency* |
| zh | Chinese (Simplified) | Han | LTR | high | no | LingoAce emergencies in Chinese; italki Chinese travel phrases; Dummies, Chinese phrases for emergencies |
| ja | Japanese | Japanese | LTR | high | no | Gyanmirai Japanese emergency phrases cheat sheet; Fire and Disaster Management Agency, ambulance guide for visitors; Tokyo Metropolitan Government emergency call page* |
| ko | Korean | Hangul | LTR | high | no | KoreanClass101 10 phrases to help you in an emergency; Ling Korean emergency vocabulary; Korean Valley emergency phrases for travel in Korea* |
| hi | Hindi | Devanagari | LTR | medium | no | Preply Hindi medical terminology; HindiPod101 10 phrases to help you in an emergency; HindiPod101 survival phrases, allergies |
| th | Thai | Thai | LTR | medium | no | ThaiPod101 survival phrases, medical assistance; Clozemaster Thai sentences about emergencies; Mondly Thai phrasebook, please call an ambulance*; Talkpal Thai emergency phrases* |
| vi | Vietnamese | Latin | LTR | high | no | Wikivoyage Vietnamese phrasebook; Ling Vietnamese emergency phrases; Preply Vietnamese travel phrases |
| id | Indonesian | Latin | LTR | high | no | Wikivoyage Indonesian phrasebook; Expat Den Indonesian health and medical emergency; IndonesianPod101 medical assistance |
| el | Greek | Greek | LTR | high | no | Wikivoyage Greek phrasebook; iLanguages Greek phrases; Greek travel phrases |
| nl | Dutch | Latin | LTR | high | no | Wikivoyage Dutch phrasebook; Dummies, Dutch phrases for emergencies |
| pl | Polish | Latin | LTR | medium | no | Wikivoyage Polish phrasebook; Elon.io, Polish emergencies and safety; Transparent Language Polish blog, emergency phrases |
| cs | Czech | Latin | LTR | medium | no | Wikivoyage Czech phrasebook; NYU Prague, allergies and dietary restrictions; Polyglot Club, Czech health and medical emergencies; Omniglot useful Czech phrases |
| hr | Croatian | Latin | LTR | medium | no | Wikivoyage Croatian phrasebook; Elon.io, Croatian emergencies; Let's Learn Croatian, help in Croatian; gov.hr, emergency services 112 and 194 |
| hu | Hungarian | Latin | LTR | medium | no | Wikivoyage Hungarian phrasebook; Talkpal, emergency and safety phrases in Hungarian; Polyglot Club, Hungarian health vocabulary |
| ro | Romanian | Latin | LTR | high | no | Wikivoyage Romanian phrasebook; Talkpal Romanian expressions for emergencies; HSE Ireland Romanian communication aid |
| sv | Swedish | Latin | LTR | high | no | Wikivoyage Swedish phrasebook; iLanguages Swedish phrases; Transparent Language Swedish emergency vocabulary |
| uk | Ukrainian | Cyrillic | LTR | high | no | Wikivoyage Ukrainian phrasebook; SpeakUA, what to do if you need a doctor or an ambulance in Ukraine |
| bg | Bulgarian | Cyrillic | LTR | medium | no | Talkpal safety and emergency Bulgarian words; Preply Bulgarian medical terminology; BulgarianPod101 survival phrases, medical assistance*; European Academy directions text and a Bulgarian lesson* |
| he | Hebrew | Hebrew | RTL | medium | no | HebrewPod101 10 phrases to help you in an emergency; Linguanaut Hebrew survival terms; Transparent Language Hebrew blog, when an emergency arises* |
| fa | Persian (Farsi) | Arabic | RTL | medium | no | Wikivoyage Farsi phrasebook; Clozemaster Persian sentences about emergencies; Talkpal Persian vocabulary for medical situations* |
| sw | Swahili | Latin | LTR | medium | no | Wikivoyage Swahili phrasebook; iLanguages Swahili phrases; Queensland Government, how to call an ambulance; DLIFLC Swahili medical module |
| tl | Filipino (Tagalog) | Latin | LTR | medium | no | Wikivoyage Tagalog phrasebook; Ling Tagalog emergency phrases; iLanguages Tagalog phrases |

A star marks a source that was seen only as a search result, not read in full. The Fire and Disaster Management Agency page for Japanese could not be read by the fetch tool and was used for the emergency number note only. The pages are linked with their address in `cross_checked_with` in `data/phrases.json`.

## Doubts and variants per language

What we ourselves are unsure about, as recorded in the data file. A native speaker can start here.

### English (en)

The wording of the base phrases; every other language is a translation of these.

No doubts recorded.

### Spanish (es)

Variant: Neutral international Spanish, formal usted (Llame). Understood in Spain and Latin America.

- Necesito medicinas / Por favor, llame a alguien por mí were composed from standard patterns; no source gave them verbatim.

### French (fr)

Variant: Standard French, formal vous. A no-break space (U+00A0) is placed before ! and ? as French typography requires; check that the device font has that glyph.

- Appelez quelqu'un pour moi, s'il vous plaît was composed from standard patterns; not found verbatim.
- Allergic with a plural allergen needs aux, which cannot be pre-written with a gap.

### German (de)

Variant: Standard German (Germany, Austria, Switzerland), formal Sie.

- Bitte rufen Sie jemanden für mich an is correct but sounds slightly stiff; no source gave it verbatim.

### Italian (it)

Variant: Standard Italian, formal Lei (Chiami).

- Al fuoco! is correct but a bit dated; a native speaker may prefer C'è un incendio! or simply Fuoco!.
- Per favore, chiami qualcuno per me was composed from standard patterns.

### Portuguese (pt)

Variant: European Portuguese wording chosen so that it is also understood in Brazil (formal 3rd-person command, Chame). Two choices lean Brazilian but are fine in Portugal: Onde fica (instead of Onde é/Onde está) and Não entendo (instead of Não percebo).

- No source confirmed Sou alérgico a, Preciso de medicamentos, Estou em perigo or Por favor, chame alguém por mim verbatim; all are standard patterns.
- Variant mix (European base, a few Brazilian-leaning choices) should be reviewed by a Portuguese and a Brazilian speaker.

### Turkish (tr)

Variant: Polite plural imperative (-in/-ın) used for requests to strangers.

- 'Alerjim var: ...' is a deliberate workaround for the dative; a native speaker may prefer 'Şuna alerjim var: ...'.
- 'Benim için birini arayın' (call someone for me) was not found verbatim in a source.

### Russian (ru)

Variant: Formal 'вы' imperative (-ите) used for requests to strangers.

- 'Я ранен / ранена' sounds like a wound; a native speaker may prefer 'Я получил(а) травму' for a fall or fracture.
- 'Позвоните кому-нибудь за меня' is natural but was not found verbatim.

### Arabic (ar)

Variant: Modern Standard Arabic, kept simple. Requests use the masculine singular imperative 'اتصل', which is the unmarked form for addressing any stranger. First-person phrases are worded so they do not change with the speaker's gender.

- MSA in an emergency may sound formal; many speakers would say it in a dialect (for example 'وين المستشفى؟' in Gulf Arabic). MSA is understood everywhere.
- The sources showed colloquial forms; 'ضللت الطريق' and 'تعرضت لإصابة' are MSA built to be gender-neutral and were not found verbatim in any source.
- 'من فضلك' was added to the ambulance, police and someone phrases for politeness. It adds length on the screen; it can be dropped.
- 'شكرا' is written without hamza and tanwin marks (plain, common spelling).

### Chinese (Simplified) (zh)

Variant: Mandarin, Simplified characters, mainland usage. Mainland emergency numbers are 120 (ambulance), 110 (police), 119 (fire).

- '请帮我打个电话' drops the word 'someone' on purpose (natural Chinese). If a literal 'call someone' is wanted, a native speaker should choose the wording.
- '我遇到危险了' and '医院在哪里？' were not found verbatim in sources but are standard patterns ('…在哪里？' was confirmed as the template).
- Uses mainland '救护车'; sources also show '急救车'.

### Japanese (ja)

Variant: Polite desu/masu form, standard Japanese, kanji and kana as normally written. In Japan 119 is the number for both ambulance and fire, 110 for the police.

- '危険な状況にいます' is correct but a little stiff; no source gave a direct match for 'I am in danger'.
- '医者が必要です' is understood but a native speaker would more often say '医者を呼んでください'.
- '私の代わりに誰かに電話してください' was not found in sources; it is the literal reading of the English.

### Korean (ko)

Variant: Polite 해요 style (-요) used throughout, standard Seoul Korean. In Korea 119 is the number for ambulance and fire, 112 for the police.

- No source gave the allergy sentence, 'I am hurt', or 'I am in danger'; these are standard constructions from own knowledge.
- '이해 못 해요' (source-confirmed) can sound a little blunt; '잘 모르겠어요' is softer but means 'I am not sure'.
- '저 대신 누군가에게 전화해 주세요' is the literal reading and may be improved by a native speaker.

### Hindi (hi)

Variant: Standard Hindi, polite 'aap' form. Written with the danda (।) as sentence end for statements. Wording avoids the gender-marked verb forms (such as 'खो गया / गई') where possible. English loanwords (डॉक्टर, एम्बुलेंस, पुलिस) are what people actually say. In India 112 is the unified emergency number, 102 or 108 for ambulances.

- 'मुझे रास्ता नहीं मिल रहा है' is a gender-neutral choice; sources use the gendered 'मैं खो गया/गई हूँ'. A native speaker should confirm it reads as 'I am lost'.
- 'मदद कीजिए' (polite) vs the sourced 'मदद चाहिए'; the shout 'बचाओ' may be more natural for danger.
- No source gave 'आग लगी है', 'मुझे पानी चाहिए', 'मैं खतरे में हूँ' or the phone request in writing; they are standard constructions from own knowledge.
- 'एलर्जी' is the standard Devanagari spelling of the loanword; the Latin romanisation uses 'allergy' as people write it.

### Thai (th)

Variant: Standard Thai. The polite particle ครับ (krap, men) / ค่ะ or คะ (kha, women) is deliberately omitted everywhere, so that the text is gender-neutral and the same for any speaker; subjects like ฉัน/ผม are also left out, as is normal in Thai. The phrases are still understood and polite enough, because 'ช่วย...ด้วย' is already a request. A speaker can add ครับ or ค่ะ aloud.

- Without ครับ/ค่ะ the questions and requests are slightly blunt in Thai but still polite enough in an emergency because of 'ช่วย...ด้วย'.
- Subject-less sentences ('หลงทาง', 'บาดเจ็บ', 'แพ้ ...') are normal Thai but a native speaker should confirm they read clearly on a large screen.
- 'ต้องการพบหมอ' (want to see a doctor) was chosen over a bare 'ต้องการหมอ'; neither was found verbatim in sources.
- Sources confirmed the ambulance pattern only in romanisation (the Thai script was written from own knowledge), and no source gave 'ไฟไหม้', 'แพ้ ...' or the phone request in Thai script.

### Vietnamese (vi)

Variant: Neutral register with 'làm ơn' (please); pronoun 'tôi' for I.

- 'Tôi cần bác sĩ' appears in sources as 'Tôi cần một bác sĩ' or 'Tôi cần gặp bác sĩ'; the shorter form is standard.
- 'Làm ơn gọi điện cho ai đó giúp tôi' was not found verbatim.

### Indonesian (id)

Variant: Standard polite Indonesian with 'tolong' for requests.

- 'terhadap' is the formal link word; sources show 'akan' or no link word. All are understood.

### Greek (el)

Variant: Formal plural imperative (-ετε) used for requests to strangers. The Greek question mark is the semicolon.

- 'Τραυματίστηκα' not found verbatim; the participle form is in Wikivoyage.
- 'Φωτιά!' and the 'call someone for me' sentence were not found verbatim in a source.

### Dutch (nl)

Variant: Standard Dutch (Netherlands and Flanders). The Dutch imperative is the same for u and je, so Bel works politely; alstublieft is used in the formal request.

- Waar is het ziekenhuis? and Bel alstublieft iemand voor mij were not found verbatim; both are standard patterns.

### Polish (pl)

Variant: Standard Polish, polite Proszę + infinitive for requests (works for any stranger).

- Proszę zadzwonić do kogoś za mnie is understandable but not found in any source; alternatives are dla mnie or Proszę kogoś zawołać.
- Gender slash forms for lost and hurt are wordy on a large display.
- Proszę wezwać karetkę (sources also list Zadzwoń po pogotowie, informal imperative); the formal Proszę wezwać form was only partly confirmed.

### Czech (cs)

Variant: Standard Czech, formal vy imperative (Zavolejte). Also understood in Slovakia in most phrases.

- Prosím, zavolejte někoho pro mě was not found in any source; it is understandable but may sound foreign. Alternative: Zavolejte prosím někomu za mě.
- Gender slash forms are wordy; Mám alergii na ... would avoid gender for the allergy line.

### Croatian (hr)

Variant: Standard Croatian (ijekavian), formal vi imperative (Pozovite). Largely understood in Bosnia, Serbia and Montenegro; liječnik is the Croatian word (Serbian: lekar/doktor).

- Požar! as a shout: Wikivoyage lists Vatra!; both are understood, but which is more natural to shout is unconfirmed.
- Ozlijeđen sam versus Povrijedio sam se (Wikivoyage form): both are correct, Ozlijeđen sam chosen as plain adjective state.
- Trebaju mi lijekovi and Molim vas, nazovite nekoga za mene were not found verbatim.

### Hungarian (hu)

Variant: Standard Hungarian, formal ön forms (Hívjon, Hívja). The allergy line uses a demonstrative so the gap needs no case suffix.

- Allergiás vagyok erre: ... is grammatical and clear but unusual; the standard form needs a suffix on the allergen.
- Kérem, hívjon fel valakit helyettem is composed from patterns and not found in any source.
- Hol van a kórház? and Szükségem van gyógyszerre/vízre were only confirmed in parts or by pattern.

### Romanian (ro)

Variant: Formal plural imperative (dumneavoastră) used for requests to strangers.

- 'Am alergie la' not found verbatim in a source; it is standard Romanian.

### Swedish (sv)

- 'Det brinner!' and 'Jag är i fara.' were not found verbatim in a source; both are standard idiom.

### Ukrainian (uk)

Variant: Formal 'ви' imperative (-іть) used for requests to strangers.

- 'Я поранений / поранена' and 'зателефонуйте комусь за мене' were not found verbatim.
- 'Де лікарня?' is shorter than the sourced 'Де найближча лікарня?'; both are correct.

### Bulgarian (bg)

Variant: Standard Bulgarian, polite plural form (вие) for requests to a stranger. Gender-neutral past-tense forms chosen where Bulgarian would otherwise mark the speaker's gender.

- 'Пострадах' (hurt) is deliberately gender-neutral but may sound slightly formal; 'Ранен съм / Ранена съм' is the common gendered alternative.
- 'Извикайте линейка / полиция' was only partly confirmed by sources (they gave 'Обадете се на бърза помощ'); the wording is from own knowledge and is standard usage.
- 'Моля, обадете се на някого вместо мен' may be improved by a native speaker to something more idiomatic like 'Моля, позвънете на някого заради мен'.
- No source gave the allergy sentence in Cyrillic; it is built from the confirmed word 'алергия'.

### Hebrew (he)

Variant: Modern Hebrew, spoken register, written without niqqud. Wording is gender-neutral where Hebrew allows it (impersonal 'דרוש לי', past-tense verbs, plural imperatives for requests).

- 'דרוש לי / דרושה לי / דרושים לי' is gender-neutral but formal. The spoken form 'אני צריך/ה' is more natural; consider offering it if a gendered variant is acceptable.
- 'הלכתי לאיבוד' and 'נפצעתי' were not found verbatim in sources (gender-neutral picks from own knowledge). 'נפצעתי' means wounded; 'נפגעתי' would be too vague.
- Sources use masculine singular imperatives ('התקשר'); plural imperatives were used here as the unmarked polite request form.

### Persian (Farsi) (fa)

Variant: Standard Persian as spoken in Iran, polite form. Uses the Persian letters (پ چ ژ گ ک ی) and the zero-width non-joiner U+200C inside words like 'شده‌ام' as in normal Persian orthography; no other control characters.

- No source gave the allergy sentence; 'به ... حساسیت دارم' is from own knowledge and is the standard construction.
- Sources show 'آمبولانس بخوانید' for calling an ambulance; 'آمبولانس خبر کنید' is the form used here (common in Iran) and was not verified in writing.
- 'کمکم کنید' (help me) was used instead of the bare 'کمک!' shown in sources.
- 'ممنون' is informal-neutral; 'متشکرم' is more formal. Both are understood.

### Swahili (sw)

Variant: Standard Swahili understood in Kenya and Tanzania; 'tafadhali' for polite requests.

- No source gives a full 'I am allergic to ...' sentence; 'Nina mzio wa ...' is built from the dictionary word.
- 'Kuna moto!', 'Niko hatarini.' and the 'call someone for me' sentence were not found verbatim.
- Ambulance spelling (ambulensi or ambulansi) and whether 'ita' or 'piga simu' sounds more natural.
- 'Nimeumia' means hurt or injured; 'Nimejeruhiwa' is a more formal alternative.

### Filipino (Tagalog) (tl)

Variant: Polite 'po' and plural 'kayo' used for requests to strangers. English loanwords are normal in Filipino speech.

- 'Allergic ako sa ...' was not found verbatim in a source; it is common code-switching.
- 'Naliligaw po ako' (I am losing my way) versus Wikivoyage's 'Nawawala ako', which usually means 'I am missing'.
- 'Nasugatan' implies a wound; 'Nasaktan ako' is a broader alternative for hurt.
- The 'call someone for me' sentence is built from grammar and was not found verbatim.

## How a native speaker can check and report

1. Open `data/phrases.json` and find your language by its code. Read all 15 phrases on a screen or in the file, and the doubts above.
2. Open an issue or a pull request at https://github.com/IT-and-MORE-Systems/simplego-app-tradecraft with the corrected strings, per phrase id (`help`, `doctor`, and so on). Say whether a phrase is wrong, stiff, rude, or just not what people say, and which variant of the language you speak (for example Brazilian or European Portuguese, Gulf or Egyptian Arabic).
3. If everything is right, say so, and give the name you want recorded and the date. A review of only some phrases is welcome too; say which.
4. A maintainer applies the corrections to `data/phrases.json`, runs `python tools/gen_tables.py` and `python tools/gen_fonts.py` (a changed phrase can need new glyphs), updates the tests and sets the status. The status of a language changes only when a named reviewer and a date are recorded in `data/phrases.json`.
5. Never send text copied from a translation tool or from a book without saying so: we cannot use it without its source.

Thank you. A translation that a native speaker has read is worth more than any table in this App.
