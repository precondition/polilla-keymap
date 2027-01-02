// Copyright 2026 precondition
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

/* Magic rules version 10.0 */

/*
 * "Magic key" is AKL jargon (https://layouts.wiki/reference/terminology/magic/).
 * Not to be confused with QMK magic keycodes (https://docs.qmk.fm/keycodes_magic)
 */

/*
 * Percentages are given relative to ngram class in a corpus composed of my
 * keylogs, and shell commands:
 * « 1 » (frequency percentage among all unigrams/monograms)
 * « 12 » (frequency percentage among all bigrams),
 * « 123 » (frequency percentage among all trigrams),
 * « 1_3 » (frequency percentage of « 1 » <something> « 3 » among all skip-1-grams)
 * etc.
 */

/*
 * RULE("text before magic key press", "text summoned by the magic key")
 *
 * The first rule that matches applies. If there is none, the magic key summons the
 * key on which the finger that pressed the last key rests. On QWERTY, that would be
 * S after W, or F after G. If the last key is already that one, it summons the key
 * above: W after S.
 *
 * - ANY_OF("abc") "d" matches « ad », « bd » and « cd ».
 * - The preceding text is made of the last PREV_KEYS_WINDOW_LENGTH keys and of what
 *   the last magic key summoned.
 * - BY_MAGIC_L and BY_MAGIC_R tell which magic key typed the end of the text. It
 *   is the previous key, not the magic key being pressed, e.g. "sc" BY_MAGIC_L is
 *   S, then MAGIC_L which typed « c ».
 * - Write the preceding text in lowercase: "be" also matches « Be » and « BE ».
 * - A key pressed with Ctrl, Alt or GUI does not type text, so it hides itself and the
 *   keys before it: after Ctrl+U G, the preceding text is "g", not "ug". Only the
 *   last key always counts: RULE("v", …) also applies after Ctrl+V.
 *
 * Pitfalls:
 * - Write the specific rules before the general ones: "up" would never apply
 *   after "p".
 * - A rule with an empty preceding text never applies.
 * - Do not separate the rules with commas: they form a single string.
 * - With Shift, the rules see the usual symbol of the key, whatever the key overrides
 *   do: ">" matches « , » (Shift + KC_DOT), "_" matches « = » (Shift + KC_MINS), ":"
 *   matches « ; » (Shift + KC_COLN) and " " matches « _ » (Shift + KC_SPC).
 *   Not fixed yet because no rule needs it and it takes about 100 bytes of flash:
 *   build_preceding_text() could look up the shifted keys in key_overrides. That does
 *   not work for KC_SPC, which only types « _ » with a one-shot Shift: prev_mods does
 *   not tell it from a held Shift.
 * - "\e" does not match Shift + KC_ESC, which has no symbol.
 * - ANY_OF only takes ASCII characters, neither ↻ nor BY_MAGIC_L.
 * - No character is special, but these are C strings: write "\"" for « " », "\\" for
 *   « \ », "\e" for Escape, "\n" for Enter, "\t" for Tab and "\b" for Backspace.
 */

// The summoned text can use the macros of SEND_STRING, except SS_DELAY:
// SS_TAP with any basic key, e.g. SS_TAP(X_HOME), and the mods, e.g. SS_LCTL("a").
// They do not link the code of send_string().

#define ANY_OF_START "\1"
#define ANY_OF_END   "\2"
#define ANY_OF(characters) ANY_OF_START characters ANY_OF_END

#define BY_MAGIC_L "◀"
#define BY_MAGIC_R "▶"

// Keys that are not text but matter in the preceding text. To use another one,
// add it here with any symbol that takes 3 bytes in UTF-8, like most arrows.
static const struct {
    char symbol[4];
    uint16_t keycode;
} magic_symbols[] = {
    {BY_MAGIC_L, MAGIC_L},
    {BY_MAGIC_R, MAGIC_R},
    {"↻", QK_REP},
};

// To summon the home row key of the finger that pressed the last key, like without
// any rule, or the penultimate one. On QWERTY, RULE("u", HOME_OF_PENULTIMATE) would
// type « cud » after C U because D is the home row key of the finger that presses C.
// Only at the start of the summoned text.
#define HOME_OF_LAST        "\5"
#define HOME_OF_PENULTIMATE "\6"

#define RULE(before, summoned) before "\0" summoned "\0"

static const char magic_left_rules[] =
    // rationale: avoid SFB and SFS.
    // ngram: « dapt » (0.00148%)
    // examples: « adapt », « adapter », « adaptation »
    /*
     * MAGIC_R types « adata », e.g. « metadata ».
     */
    RULE("ada", "pt")

    // rationale: avoid SFB.
    // ngram: « ao » (0.00980%)
    // examples: « août », « lmao »,  « chaos », « kaomoji »
    RULE(ANY_OF(" mfh'\"k") "a", "o")
    RULE("a", HOME_OF_PENULTIMATE)

    // rationale: avoid SFB.
    // ngram: « bd » (0.01193%)
    // examples: « :bd » (buffer delete), « lambda », « kbd »
    RULE(ANY_OF(";:mk") "b", "d")

    // examples: « about », « obtention »
    RULE("b", HOME_OF_PENULTIMATE)
    RULE("c", "s ")

    // rationale: reduce typing and typos.
    // ngram: « between␣ »
    RULE("be", "tween ")

    /*
     * « rex » (0.00018%) < « req » (0.01271%)
     */
    RULE("re", "q")

    // rationale: avoid SFB and SFS.
    // ngram: « depth » (0.00110%)
    /*
     * 93% of « dept » come before « h ». Without a space because only 25% of « depth »
     * come before one. MAGIC_R can follow to type it.
     */
    RULE("dep", "th")

    // rationale: avoid SFS.
    // ngram: « ved␣ » (TODO%)
    // examples: « moved »,  « removed »,  « served »,  « solved »
    RULE("ve", "d ")

    // rationale: avoid SFS.
    // ngram: « ces », « ges », « sec », « pet », « tep », « len », « det », « nel »
    // examples: « pieces », « changes », « second », « competition », « step »,
    // « length », « detect », « personnel »
    RULE("e", HOME_OF_PENULTIMATE)

    // rationale: avoid SFB.
    // ngram: « gs␣ » (0.009239%)
    // examples: « args », « begs », « bugs », « configs », « logs », « imgs »,
    // « things in », « settings and », « main(args string[]) »
    RULE(ANY_OF("aeuiomnr") "g", "s ")

    // rationale: reduce typing.
    // ngram: « git␣ » (0.30964%)
    // examples: « git st », « git add », « git commit »
    RULE("g", "it ")

    // rationale: avoid SFS.
    // ngram: « ␣⇧I␣w »
    // examples: « I was »,  « I would »,  « I want »,  « I wonder », « I wish »
    RULE(" i", " w")
    // rationale: reduce typing. With its space to avoid a left thumb SFB.
    // MAGIC_R can follow: W, I, MAGIC_L, MAGIC_R gives « with the ».
    // ngram: « with␣ »
    RULE("wi", "th ")
    RULE("i", HOME_OF_PENULTIMATE)

    // examples: « alors »
    RULE("l", HOME_OF_PENULTIMATE)

    // rationale: avoid SFS.
    // ngram: « ano » (TODO%)
    // examples: « another »,  « piano »,  « anonyme »,  « nano »
    RULE("ean", "ly ") // e.g. « cleanly »
    RULE("an", "o")

    // rationale: avoid SFB:
    // ngram: « nly␣ » (0.01736%)
    // examples: « only if »,  « only one »,  « cleanly undo »,  « certainly helps »
    RULE("n", "ly ")

    /*
     * « top » (0.015466%) > « toa » (0.000580%)
     * « lon » (0.02627%) > « loa » (0.0092%)
     */
    RULE(ANY_OF("tl") "o", HOME_OF_PENULTIMATE)

    // rationale: reduce typing.
    // ngram: « q! » (TODO%)
    // examples: « :q!⏎ »
    RULE("q", "!")

    // rationale: typing reduction, avoid redirect and typos.
    // ngram: « trans » (0.01436%)
    // examples: « translate », « transfer », « transaction », « transparent »
    /*
     * The left hand goes from the index to the pinky and back, so the A of the right hand
     * often comes before R, e.g. « tarnsport ». MAGIC_R still types « tree ».
     */
    RULE("tr", "ans")

    // rationale: avoid SFB and SKB.
    // ngram: « rr » (0.09392%)
    // examples: « bizarre », « correct », « erreur », « array »
    RULE("r", "r")

    // rationale: avoid SFS.
    // ngram: « ted » (0.04675%)
    // examples: « expected », « dedicated », « accented »
    RULE("t", "ed ")

    // rationale: avoid SFS
    // ngram: « kub » (TODO%)
    // examples: « kubectl », « kubernetes », « kubelet »
    RULE("ku", "b")
    RULE("u", HOME_OF_PENULTIMATE)

    // rationale: avoid SFB.
    // ngram: « vb » (TODO%)
    // examples: « vb » (enter visual mode, go back once), « file.vb », « VB.NET », « VBA »
    RULE("v", "b")

    // rationale: typing reduction, avoid ring-pinky outer row skip and SFS.
    // ngram: « would␣ »
    // examples: « would be »,  « would have »
    /*
     * With its space to avoid a left thumb SFB: 89% of « ould » come before a space,
     * and 7% before the « n » of « wouldn't », « couldn't », etc.
     * MAGIC_R can follow: W, MAGIC_L, MAGIC_R gives « would the ».
     * Replaces « wo » (0.07773%), which was there to avoid a row skip scissor.
     */
    RULE("w", "ould ")

    // rationale: avoid SKB and SFB.
    // ngram: « xx » (0.02115%)
    // examples: « xx » (delete 2 chars in Vim), « xxd »,  « `xxx_ENABLE »
    /*
     * « xr » (0.00070%) < « xx » (0.02115%)
     */
    RULE("x", "x")

    // rationale: avoid SFB.
    // ngram: « zt » (0.00007%)
    // examples: « zt » (reposition current line at top of the window, see :help scroll-cursor)
    /*
     * The frequency of the bigram might look abysmally small but
     * that's because I never used vim folds before my job. Obviously,
     * I cannot run a key logger on my work computer without raising
     * alarms in the IT department so I cannot gather more
     * representative figures.
     */
    RULE("z", "t")

    // rationale: avoid LSB and SFS.
    // ngram: « :find␣ » (TODO%)
    // examples: TODO
    RULE(":", "find ")

    // rationale: reduce typing.
    // ngram: « %s/\v//gc »
    RULE("%", "s/\\v//gc" SS_TAP(X_LEFT) SS_TAP(X_LEFT) SS_TAP(X_LEFT) SS_TAP(X_LEFT))

    // rationale: typing reduction.
    // ngram: « ```⇧⏎<paste>⇧⏎``` »
    // examples: pasting code in a Markdown code block in a chat box
    /*
     * Shift+Enter makes a new line without sending the message in chat
     * apps. A code block is rather followed by Enter than by a space, so it
     * can be on MAGIC_L, which shares its thumb with KC_SPC.
     */
    RULE("`", "``" SS_LSFT("\n") SS_PASTE SS_LSFT("\n") "```")

    // rationale: typing reduction.
    // ngram: « ~/. » (0.00291%)
    // examples: « ~/.vimrc », « ~/.config »
    RULE("~", "/.")

    // rationale: avoid SFB.
    // ngram: « << », « >> », « || »
    // examples: quotes, indent actions
    RULE("<", "<")
    RULE(">", ">")
    RULE("|", "|")

    // rationale: avoid SFS and reduce typing.
    // ngram: « ⎋:x⏎ »
    RULE("\e", ":x\n")

    // Exception to the « however » rule below.
    // examples: « showed », « shower »
    RULE("show" BY_MAGIC_R, "e")

    // rationale: typing reduction.
    // ngram: « however » (TODO%)
    /*
     * H, MAGIC_R (« ow »), MAGIC_L (« ever »).
     * « howe » is almost always followed by « ver ».
     */
    RULE("how" BY_MAGIC_R, "ever")

    // rationale: typing reduction.
    // ngram: « keyb » (0.03219%)
    // K, MAGIC_R (« ey »), MAGIC_L (« board »).
    RULE("key" BY_MAGIC_R, "board")

    // rationale: avoid SFB.
    // ngram: « <MAGIC_R>e »
    RULE(BY_MAGIC_R, "e");

static const char magic_right_rules[] =
    // rationale: avoid SFS.
    // ngram: « i_y » (0.05519%), mostly « ity » (0.03958%), « ify » (0.00311%),
    // « ily » (0.00281%) and « iry » (0.00213%)
    // examples: « city », « specify », « daily », « IPython », « eikyou » (影響), « tiny »
    /*
     * Not for « rip », e.g. « subscription », nor the other « in », « ic », « is »
     * and « iv », where MAGIC_R types « final », « services », etc.
     * This must stay before the rules of the last letter alone.
     */
    RULE("rip", "tion")
    RULE("i" ANY_OF("bdfgklmprt"), "y")
    RULE("tin", "y")

    // rationale: avoid SFS.
    // ngram: « kip » (0.00335%), « kap » (0.00201%), « dup » (0.00194%)
    // examples: « skip », « duplicate »
    /*
     * MAGIC_L still types « t », but « o » after « ka ».
     * Not for « da », where MAGIC_R types « data », nor « va », « ku », « di », « bi »
     * and « bu », which come more often before « t ».
     * This must stay before the rules of « a », « i » and « u ».
     */
    RULE("k" ANY_OF("ai"), "p")
    RULE("du", "p")

    // rationale: avoid SFS and reduce typing.
    // ngram: « data » (0.02333%)
    // examples: « data », « database », « metadata »
    /*
     * MAGIC_L still types « t », e.g. « date », « validation ».
     */
    RULE("da", "ta")

    // rationale: avoid SFB.
    // ngram: « ao » (0.00980%)
    // examples: « août », « lmao »,  « chaos », « kaomoji »
    RULE(ANY_OF(" mfh'\"k") "a", "o")
    RULE("a", HOME_OF_PENULTIMATE)

    // rationale: typing reduction and avoid SFS.
    // ngram: « scre » (0.00500%)
    // examples: « screen », « screenshot »
    /*
     * After the combo S + C. « scr » is the combo then R, and S MAGIC_L MAGIC_R
     * still types « scr ». This must stay before « c » → « es ».
     */
    RULE("sc", "reen")

    // rationale: avoid SFS.
    // ngram: « ces » (0.03377%)
    // examples: « ␣ces␣ »,  « access »,  « exercices »,  « process »
    RULE("c", "es")

    // rationale: typing reduction.
    // ngram: « understand » (TODO%)
    // examples: « understand »,  « understanding »,  « misunderstand »
    RULE("und", "erstand")

    // rationale: typing & typo reduction.
    // ngram: « description » (TODO%)
    // examples: « description »,  « descriptions »
    /*
     * Replaces « dev »: its SFS is not too bad whereas « description »
     * is a lot more frequent and annoying to type.
     */
    RULE("d", "escription")

    // rationale: avoid SFB.
    // ngram: « f" » (TODO%)
    // examples: « f"python interpolated f-string" »
    RULE("f", "\"")

    // « :%s/re/p/gc »
    RULE("/g", "c")

    // rationale: avoid SFS.
    // ngram: « ges » (0.02286%)
    // examples: « messages »,  « changes »,  « pages »,  « gestion »
    RULE("g", "es")

    // rationale: typing & typo reduction (too many accidental h⏎ and oh⏎)
    // ngram: « how » (0.02984%)
    // examples: « how »,  « show », « somehow », « however »
    RULE("h", "ow")

    // rationale: avoid SFS.
    // ngram: « hif »
    // examples: « shift », « Ctrl+Shift », « chiffre »
    RULE("hi", "f")

    // rationale: avoid SFS.
    // ngram: « gic »
    // examples: « logic »,  « magic »,  « logical »,  « logiciel »
    RULE("gi", "c")

    // Without the space that MAGIC_L types.
    // examples: « without », « within », « with, »
    RULE("wi", "th")

    // rationale: avoid SFS.
    RULE("i", HOME_OF_PENULTIMATE)

    // rationale: avoid SFS-2.
    // ngram: « jour » (TODO%)
    // examples: « jour », « bonjour », « aujourd'hui », « journey »
    RULE("j", "our")

    // rationale: typing reduction.
    // ngram: « key » (0.16374%)
    // examples: « key », « keyboard », « keymap », « keycode »
    /*
     * On MAGIC_R because 57% of « key » come after a space: MAGIC_L would be a left
     * thumb SFS. MAGIC_L still types « kt ».
     */
    RULE("k", "ey")

    // examples: « along »,  « alone »,  « alongside »,   « pantalon »,   « standalone »,
    // Otherwise, the default rule avoids a SFB, e.g. « ln -s ».
    RULE("al", "on")

    // rationale: avoid SFS.
    // ngram: « m␣" » (TODO%)
    // examples: « git commit -m "msg" »
    RULE("m", " \"")

    // rationale: avoid SFS.
    // ngram: « nal » (0.02550%)
    // examples: "final",  "terminal",  "personally",  "original", "national"
    /*
     * Especially important to avoid the double SFS in « onal ».
     */
    RULE("n", "al")

    // rationale: avoid row skip scissor.
    // ngram: « ow » (0.10844%)
    // examples: « how »,  « know »,  « down »,  « now »,  « Windows »
    RULE("o", "w")

    // Make typing « update » and « updating » more comfortable.
    RULE("up", "date")

    // rationale: typing reduction and avoid SFB.
    // ngram: « ption » (0.01081%)
    // examples: « option », « exception », « encryption », « subscription »
    /*
     * MAGIC_L still types « t », e.g. « optimal », « except ».
     */
    RULE("p", "tion")

    // MAGIC_R after a space types « the »: make it easier to type « there » and
    // « these » without SFS.
    RULE(" ther", "e")
    RULE(" thes", "e")

    // rationale: avoid SFS.
    // ngram: « ree » (0.02534%)
    // examples: « free »,  « screen »,  « three »,  « freeze »
    /*
     * The most frequent letter preceding « ee » is R but various
     * constraints and design choices led R to occupy the same finger
     * as ↻. This magic rules fixes the deficiency.
     */
    RULE("r", "ee")

    // rationale: avoid SFB.
    // ngram: « sg » (0.00539%)
    // examples: « msg », « disgusted »,  « disguised »
    RULE("s", "g")

    // rationale: typing reduction and avoid the outward roll from the bottom row to
    // the top one.
    // ngram: « way » (0.01417%)
    // examples: « way »,  « always »,  « away »,  « anyway »
    /*
     * Without a space because only 55% of « way » come before one, and 30% come
     * before « s ». It is on MAGIC_R because MAGIC_L and KC_SPC would be a SFB.
     */
    RULE("w", "ay")

    // rationale: avoid SKB and SFB.
    // ngram: « qq » (0.01282%)
    // examples: « gqq » (format current line), « qqun »,  « qqch »,  « qqs »
    RULE("q", "q")

    // examples: « thumb »,  « human »,  « humain », « thumbnails »
    /*
     * The default rule would have produced « hu⏎ » which is not very helpful.
     */
    RULE("hu", "m")

    // rationale: avoid SFS.
    // examples: « but »,  « put »,  « custom »,  « input »,  « such »,  « dessus »
    RULE("u", HOME_OF_PENULTIMATE)

    // rationale: avoid SKB and SFS.
    // ngram: Ctrl+(Shift+)V⏎
    // examples: « ␣<paste>⏎ » with HOMERET held as Ctrl: tapping
    // HOMERET again would be a SKB, and MAGIC_L would be a left thumb
    // SFS after the space.
    RULE("v", "\n")

    // rationale: avoid SKB and SFB.
    // ngram: « xx » (0.02115%)
    // examples: « xx » (delete 2 chars in Vim), « xxd »,  « xxx_ENABLE »
    /*
     * « xr » (0.00070%) < « xx » (0.02115%)
     */
    RULE("x", "x")

    // rationale: avoid SFB.
    // ngram: « ying » (0.00561%)
    // examples: « annoying »,  « saying »,  « buying »
    /*
     * « yi » is almost always followed by « ng » (« ying » makes up 0.68375%
     * of all tetragrams starting with « yi »). Exceptions include
     * « yikes » (0.04580%), « yield » (0.02181%) and « yank inner » Vim
     * commands (0.24863%) like « yiw ».
     */
    RULE("y", "ing")

    // rationale: avoid SFB.
    // ngram: « zb » (0.00012%)
    // examples: « zb » (reposition current line at bottom of the window, see :help scroll-cursor)
    /*
     * The frequency of the bigram might look abysmally small but
     * that's because I never used vim folds before my job. Obviously,
     * I cannot run a key logger on my work computer without raising
     * alarms in the IT department so I cannot gather more
     * representative figures.
     */
    RULE("z", "b")

    // rationale: avoid ring-pinky LSB.
    // ngram: « ./ » (0.04388%)
    // examples: « ./program »,  « ./hid_listen »,  « require('./config.json'); »
    RULE(".", "/")

    // rationale: typing reduction.
    // ngram: « '<paste>' », « "<paste>" » or « `<paste>` »
    // examples: « git commit -m '<paste>' »,  « grep "<paste>" »,
    // inline code in Markdown
    /*
     * Replaces « 'h » (0.00944%), which was only there to avoid a SFB.
     * Shift + KC_QUOTE types « " », so close with the same quote.
     * Inline code is often followed by a space, so « ` » is on MAGIC_R to
     * avoid a left thumb SFB.
     */
    RULE("'", SS_PASTE "'")
    RULE("\"", SS_PASTE "\"")
    RULE("`", SS_PASTE "`")

    // rationale: avoid SFS and reduce typing.
    // ngram: « ⎋:q⏎ »
    RULE("\e", ":q\n")

    // rationale: typing reduction.
    // ngram: « ␣the » (0.27805%)
    // examples: « in the », « of the », « with the »,  « and then »
    RULE(" ", "the")

    // rationale: avoid LSB.
    // ngram: « o↻k » (0.01618%)
    // examples: « look »,  « looks »,  « took »,  « notebook »,  « hook »
    /*
     * « o↻er » (0.00000%) < « o↻k » (0.01618%)
     */
    RULE("o↻", "k")

    // rationale: avoid ring-pinky LSS.
    // ngram: « ../ » (TODO%)
    // examples: « cd ../ », « ../my_script.sh », « cp ../out.xml ../before.xml »
    RULE(".↻", "/")

    // rationale: avoid SFS.
    // ngram: « ↻er » (TODO%)
    // examples: « different »,  « better »,  « passer »,  « aller »,  « letter »
    RULE("↻", "er")

    // rationale: typing reduction and consistency.
    // ngram: « ␣the » (TODO%)
    // examples: « git commit the »
    RULE(" " BY_MAGIC_R, "the")

    // Exception to the « however » rule below.
    // examples: « showed », « shower »
    RULE("show" BY_MAGIC_R, "e")

    // rationale: typing reduction.
    // ngram: « however » (TODO%)
    // H, MAGIC_R (« ow »), MAGIC_R (« ever »), like with MAGIC_L.
    RULE("how" BY_MAGIC_R, "ever")

    // rationale: consistency with MAGIC_L.
    // ngram: « <MAGIC_R>e »
    RULE(BY_MAGIC_R, "e")

    // rationale: avoid redirect and typos.
    // ngram: « scr » (TODO%)
    // examples: « script »,  « scroll »,  « describe »,  « subscribe »
    /*
     * S, MAGIC_L (« c »), MAGIC_R (« r »).
     * S MAGIC_L R is a redirect which I often mistyped as « srr ».
     * This takes precedence over « sc␣ » (« misc␣ », « desc␣ »).
     * Not for « screen »: S MAGIC_L R MAGIC_R gives « scree »
     * without a right thumb SFB.
     */
    RULE("sc" BY_MAGIC_L, "r")

    // G, MAGIC_L (« it␣ »), MAGIC_R (« commit␣ »).
    // Avoid the KC_G MAGIC_L KC_C SFS.
    // ngram: « commit␣ »
    RULE("git " BY_MAGIC_L, "commit ")

    // e.g., KC_T MAGIC_L MAGIC_R for "I creaTED THE ",
    // KC_G MAGIC_L MAGIC_R for "brinGS THE ",
    // KC_COLN MAGIC_L MAGIC_R for ":FIND THE ".
    RULE(" " BY_MAGIC_L, "the")

    // rationale: avoid SFB.
    // ngram: « _<MAGIC_L>␣ », « __<MAGIC_L>␣ »
    /*
     * the main reason why there may seem to be more magic rules on the
     * right hand is that MAGIC_R does not cause SFBs with KC_SPACE
     * whereas MAGIC_L has a nasty tendency to trade a non-thumb SFB or
     * SFS by a left thumb SFB or SFS if the sequence ends with a space
     * (almost) directly after. This magic rule helps to at least
     * alleviate the « <MAGIC_L>␣ » SFB. The « <MAGIC_L>_␣ » SFS cannot be
     * bypassed though.
     */
    RULE(BY_MAGIC_L, " ");
