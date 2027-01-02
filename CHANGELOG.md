# Changelog — Fase Groove Arranger

## 0.127.0

A deep revision of the music: every song decides who leads, who supports and who is silent.

**New**

- **The instruments have a role, different from song to song.** In one the piano carries everything; in another it holds a chord and goes silent, plays an arpeggio, answers in the gaps, plays a line of single notes or waits for the drop. The guitar, the bass, the strings and the lead change the same way. Before, everybody played all the time, almost alike.
- **Fourteen ways of building a song:** the piano’s, the melody’s, the bass’s, the guitar’s, a conversation, an arpeggio that never stops, everything kept for the last drop, and more. Each style uses the ones that suit it.
- **REGENERATE CLIP and REGENERATE TRACK really change the part.** A busy piano can become two chords and silence, or the other way round. Each style has its own ways of playing. The lead of a single clip changes its melody, not its role.
- **The snare and the hats change their figure too when you regenerate them** in Soulful, Gospel, Deep and Disco; in Neo Soul and Chill the soft strokes change. The same figure used to come back nearly every time.

**Music**

- **Real rests.** The piano is silent for whole phrases, then comes in, and you hear it arrive. The band plays over a quarter fewer notes on average.
- **No longer always off the beat.** About half of the piano’s chords now fall on the beat: pulses, held chords, broken chords, notes doubled at the octave.
- **The bass plays another way from song to song:** a held root, between the kicks, octaves, walking, sixteenths, or a few notes and a gap.
- **Melodies easier to sing.** The lead repeats its notes, moves by step and makes one leap in a phrase. In some songs it sings only the call and leaves the answer to another instrument.
- **The breaks grow** towards the return, and the piano climbs through the build-up without falling back.

**Fixes**

- **NEW FEEL no longer changes a note** of the piano, the guitar and the bass: it could move a voice of a chord or drop a string.
- **A groove extracted from a clip** now applies to these parts too.
- **The guitar no longer jumps an octave** for a single stroke when it answers the melody.

Songs already saved do not change until you regenerate them.

## 0.126.0

Every song is read once more at the end, and the styles are easier to tell apart.

**New**

- **Chill, Gospel and Neo Soul have their own bass and piano phrases.** They used to borrow them from Deep House and Soulful. The ’90s Piano House bass now skips the beat, like an organ bass.
- **Something happens once in the last drop of Techno and Electro House too.** The kick stops for a bar, the hats or the bass for two, or the riff is left alone. In every style, what happens and where changes more from song to song.
- **Build-ups with one hand leading at a time.** When the roll starts early, the kick and the hat wait. Jackin’, Garage, Neo Soul, Chill, Afro and Latin have four ways up on their own drums.

**Music**

- **The drop always leads the verses,** by at least 3% in attacks a bar, in every style. Deep House and Chill were allowed to stay level.
- **Fewer crowded off-beats.** The check now runs on the finished parts and covers intros, build-ups and outros too.
- **Each style has a minimum and a maximum for its verses.** The verse no longer loses so many notes that the accompaniment thins out.
- **In Chill and Neo Soul a verse that returns plays fuller** than the first, nearly always.
- **In Latin House the lead and the guitar stay on the clave in the drops too,** not only in the verses.
- **The build-up that announces the riff announces the one you hear in the drop.** Before, it could play an earlier version of it.

**Fixes**

- **The lead’s bends always follow its notes.** After some APPLY operations they could be missing or belong to an earlier version of the melody.

Songs you have already saved do not change until you generate them again.

## 0.125.0

FEEL plays the notes instead of writing them again, and the lead always has room.

**New**

- **FEEL is now gradual and no longer changes the notes.** At 0 % everybody is on the grid of the groove. Going up brings a player’s timing, dynamics and touch: phrase accents, steps tied and leaps let go. Go back to the value you had and the song is identical. The kick never moves.
- **Chords always clear of the lead.** Piano and guitar leave out or shorten the notes that would hold a semitone against the melody. It is on from the start, and you turn it off in the menu beside GENERATE SONG.
- **Separate variation for drums, accompaniment and lead,** in the same menu. Each one can follow the song or have its own level.
- **Quantize and humanize** in one gesture, from the clip menu or with **Shift+H**.

**Fixes**

- **APPLY on a single section or clip leaves the notes as they were.** Before, mostly in build-ups, it could write some of them again.
- **FEEL no longer deletes the notes you edited by hand.** It plays them without writing them again.
- **In broken grooves the off-beat kick has a fixed level.** Before, every hit had another velocity.

Songs you have already saved do not change until you generate them again.

## 0.124.0

You decide how much the song changes from one section to the next, and your structures go from project to project.

**New**

- **Variation between sections,** in the menu beside GENERATE SONG. From 0 %, verses and drops nearly like the first ones, to 100 %, another accompaniment. 50 % is the song as it is written, and you can always go back to it note for note.
- **Song structure,** in the same menu. Ready lengths of 3:30, 6:00 and 7:30, structures of yours to save and use in any project, and the choice to keep them when you generate a new song.
- **AI COMPOSER checks the model’s notes.** Every part stays in its range, the sub under the bass, and the accompaniment holds no semitone against the lead. The model also receives clearer rules on chords, density and structure.
- **AI requests stay in the project,** with date and model, and you can take them up again from PREVIOUS. Keys are never saved.
- **More in the export.** The MIDI file and the arrangement sheet carry genre, BPM, scale and the chords of each section.

**Music**

- **Hi-hat, ride, shaker and tambourine breathe with the phrase.** They arrive, sit back and open up toward the end of the eight bars. The kick does not change, and Techno and Electro House stay even.
- **The counter melody avoids semitones with piano, guitar and strings** in short notes too.

**Fixes**

- **In Deep House the sub could stay above the bass** when the bass passed through a lower note. Now it stops.
- **NEW ARRANGEMENT brings each section’s chords along with it.** The chord names could stop matching the notes.

Songs you already saved do not change until you regenerate them.

## 0.123.0

What you write by hand stays yours, and the band takes its ideas further.

**Fixes**

- **Notes you retouched on Sub bass and Counter melody are no longer lost.** Regenerating one clip of the piano, the bass or the Lead used to rewrite both parts in the whole song. Now they follow the band only in the bars that changed, and a clip you retouched stays as it is until you regenerate it.
- **Deleting one of two counter melodies, or of two subs, no longer changes the other,** not even after saving and reopening the project.
- **The sub is never above the bass,** also when the bass goes below its lowest E.

**Music**

- **The sub doubles the bass less.** It chooses the register where fewest notes are at the same pitch. In Techno and Electro House, where the bass already lives down there, it holds the floor under the line instead of repeating its attacks.
- **The counter melody grows from the lead’s phrase.** It takes up its outline: upside down while it goes along with it, as the lead sings it where it closes the eight bars.
- **Something always comes of the last drop’s moment.** Where the lead leaves no room for the piano or the guitar, a piece of the hook goes to the bass, and in Afro and Latin House to the congas. It happened in six songs out of ten; now in nearly all of them, within four bars.
- **Later verses develop the harmony more often.** Also when the progression already ends on the dominant: the second time another road leads to it.
- **The bass breathes in the eighth bar again.** When the bar had two chords the pause was filled in. Now it is silent and says the chord as it comes back.

Projects saved with an earlier version open as before. In those, Sub bass and Counter melody follow the band again once you have regenerated them.

Songs you already saved do not change until you regenerate them.

## 0.122.0

A new sub bass and a new counter melody, bass lines and hooks you remember, and a project that always gives back the same song.

**Music**

- **The sub bass is new.** It plays the bass line’s own notes, one or two octaves below, without its ornaments: held, tight or steady, by style and by song. It used to hold the chord’s root under whatever the bass was doing, and the two low notes beat against each other. It also plays when the bass is muted.
- **The counter melody is new.** A second tune with an idea of its own, two bars long, that comes back and is answered every eight bars. It moves where the lead holds or rests and goes by step, mostly against the lead’s direction. Long lines in the sung styles, clipped answers in the chopped ones, a loop in Techno and Electro House, the clave in Afro and Latin House.
- **REGENERATE TRACK on Sub bass and Counter melody gives another part.** It used to write the same one again.
- **Songs that turn on two bars.** Every song used to go round four chords or more. Now a share of them, different for each style, goes round two bars, as the style does: often in Deep House and Jackin’, seldom in Gospel, never in Afro House, which has its own.
- **The bass repeats its phrase.** In three songs out of four, outside Afro, Latin and the electronic styles, over the same chords it says the same thing again instead of changing at every turn: that is how you come to remember it.
- **Afro, Latin, Deep House and Chill have hooks that stay in your head.** The first bar is said again with another ending. The hooks built this way were one or two in ten; now they are about half.
- **The strings leave room for the melody two octaves up as well.** In Chill they could hold a semitone under it for bars.

**Fixes**

- **Changing key changes every clip.** In one song out of three, a few clips stayed in the old key, or did not come back with it.
- **APPLY no longer depends on what you did before.** After changing tempo, bass mode or strings mode, or muting a track, some parts stayed written for the previous settings. Now you hear the song of the settings you see, and if you go back you find the first one again.
- **A project opened again is the one you saved.** APPLY on a single track of a reopened project could rewrite piano, strings, guitar and lead with other notes. Projects saved from this version on keep what is needed.
- **DENSITY, SWING and FEEL respect VOCALS PRESENT.** Moving them could take the parts back into the singer’s range.
- **VOCALS PRESENT on and then off gives back the song you had.** The button rewrote keys, strings, guitar and Lead one at a time, and turning it off did not bring back the same notes. Now the song is the one APPLY writes. Bass, drums and added parts you edited stay as they are.
- **The bass is silent in every stop before a drop** and leaves the mix-out clean also when the chord changes in the middle of the bar.
- **Deleting an added track no longer changes the others,** and an audio clip on one of these tracks is no longer emptied.

The code that writes the band has also been tidied up: hundreds of repeated passages now live in one place.

Songs you already saved do not change until you regenerate them.

## 0.121.0

Tunes you can sing after one listen, a moment nobody can predict, and drops that arrive in full.

**Music**

- **The hook grows from one small idea.** In many songs a cell of three or four notes is said, said again and answered, instead of a line that leaps from place to place. The melody leaps once in a bar and then walks (Dance Stabs keeps its wide jumps). The hooks remain all different.
- **The moment of the last drop has two new forms.** Besides striking together, the bass that sings and the bass that falls silent, the band can stop on the first beat of two bars and leave the melody alone, or the piano or the guitar can sing with the melody, a third or a sixth below.
- **You no longer know where it will come.** It was always at the same few bars; now it is placed by what the melody does there, in any phrase but the last bars. Dance Stabs and Neo Soul no longer always choose the same one. It also comes in every 16-bar drop, where one in three went without.
- **Something comes of it.** In most songs, after the moment the piano or the guitar takes up a piece of the hook and carries it over the barline into the next phrase, instead of everyone going back to their place. Afro and Latin House keep their congas’ answer.
- **Drops arrive in full.** Every phrase used to start at its softest bar and swell the same way, so the drop came in on its weakest one. Now a drop comes in strong and then gives way, and the phrases after it take turns in shape. The kick keeps its velocity.
- **The bass of the build-up stays under the drop.** It grew louder than the line it announces, and the arrival felt like a step down.
- **In Electro House the last drop recalls the first bass line.** It opens on it for six bars, then goes its own way.
- **’90s House, Dance Stabs and Latin House open their hooks in more ways.** In Latin one song in three began on the same rhythm; now one in eight.

## 0.120.0

The last chorus is the same song, and something happens there that happens nowhere else.

**Music**

- **Every song has its moment.** Once only, in the last drop of the played styles: the band stops and strikes the hook’s rhythm together over the kick, or the bass sings the hook with the melody for two bars, or the bass is silent for two bars and then comes back. Which of the three, and where, changes from song to song. With **VOCALS PRESENT** it stays, under the singer.
- **The bass line belongs to the song.** In Soulful, Gospel, Deep House, Neo Soul and Chill the last drop came back on another line: less than half of the first one’s strokes were left. Now the same line returns, and then develops. The verses do the same.
- **You hear sooner who takes the word.** When the hook returns, in two songs out of three the piano, the guitar or the congas answer the melody within the first eight bars. It used to be four in ten.
- **The bass lets the answer through.** While a hand has the word, the bass keeps the strokes that carry the chord and leaves the others.
- **The last word is the melody’s.** When it closes a phrase with two notes, piano and guitar no longer happen to strike both along with it: they leave it one of its own.
- **In Latin House the bass carries the new chord in.** Where the harmony changes in the middle of the bar, the off-beat stroke before it already has the new root and rings into the chord. It used to stop just before, or keep the old note. Beat three stays free.
- **In Techno the floor moves under the riff.** For eight bars of the last drop the bass moves to another note of the key: the riff stays identical and sounds as if the chord had changed.
- **One hi-hat in Techno and Electro House too.** The closed one doubled every stroke of the open one; now it leaves it the place.

**Fixes**

- **The congas no longer lose strokes** when their note is at the edge of the MIDI keyboard (0 or 127), and they keep their three drums even if you change the track’s note.
- **The bass no longer ends more than four phrases in a row the same way.** In some songs it went up to seven, rests left out.
- **The tom and the cowbell step back only if the congas play.** With the congas on MUTE they stayed softer for no reason.

Songs you have already saved do not change until you regenerate them.

## 0.119.0

Chords have a rhythm of their own, and the bass follows them.

**Music**

- **Chords no longer always last one bar.** In the house styles with four chords in the chorus, about one song in three changes its pace: the first chord holds for two bars, a long one leans on a short one, or the last bar has two. In other songs it is the last chorus that hurries its ending.
- **A still verse, a moving chorus.** In some songs the verse stays on two long chords and the chorus changes twice as fast.
- **The bass plays the second chord of the bar too.** In Afro House it was nearly always silent there, or stayed on the notes of the first. Now it plays the root almost every time. In one song out of four it may hold the tonic on purpose.
- **Guitar and pad no longer strike a semitone away from the other parts.** It happened often in Funky & Disco and Jackin’: the guitar played the seventh while the piano or the melody struck the tonic. Now the seventh becomes a sixth, or the nearest note of the chord.
- **The piano makes room for the melody.** Where an inner note of the chord ground against the lead a semitone away, it now becomes another note of the same chord. You hear it most in Latin House, Afro House, Jackin’ and Funky & Disco.
- **People could really play the band.** The hi-hat is open or closed, never both at once. When the drummer goes to the toms, the closed hat and the ride stop; in a build-up the roll is laid over the groove. The piano’s chords fit in two hands, in ’90s Piano House too.
- **The pad no longer jumps between registers.** In Funky & Disco and Latin House it could move two octaves at every chord. Now it goes from one chord to the next by the nearest way, and its notes almost never stay a semitone away from the piano or the melody.
- **The bass jumps an octave at most** in the played styles.
- **SWING, DENSITY and FEEL no longer change the bass line.** Moving these header controls made the bass lose its early strokes on the chord changes.
- **Latin House has more choruses**, with the cadences of the montuno. The hook is easier to recognise when it returns.

**App**

- The ruler writes a chord that lasts two bars once, instead of repeating it at every bar.

Songs you have already saved do not change until you regenerate them.

## 0.118.0

Every song has more of its own: the chords of the chorus, the build-ups, the openings, the claps.

**Music**

- **Choruses have more chord progressions.** Piano House, Soulful, Funky & Disco and ’90s Piano House had seven, and in Piano House the same one came back in one song out of three. Now there are about three times as many. In one song out of three the chorus has two phrases: it starts the same and ends another way.
- **The hook is easier to recognise.** In many songs the second drop starts on the same two chords as the first, so the melody returns as it was.
- **Piano House, Soulful and ’90s Piano House in minor keys too.** Piano House and Soulful were always in a major key.
- **Every build-up is different.** The first bars were nearly empty and the roll was always the same. Now the snare, clap, toms and kick grow in ten ways, and two build-ups of a song are never the same.
- **Intros and outros change from song to song.** Who comes in first and who stays last changes. The kick and the eight-bar phrases stay regular, for the mix.
- **Different breaks in Techno and Electro House.** They were nearly all alike. Now the riff may stay alone, or the bass, the percussion, one long chord, or a half-time beat.
- **Techno stabs have more rhythms**: from eight figures to twenty.
- **Claps and hats change in the house styles.** The clap stays around two and four, with different answers. In Latin House it follows the clave.
- **The hands no longer clash.** In build-ups in a minor key the bass held a note a semitone from the chord. In breaks the guitar, the pad and the piano held neighbouring notes for a whole bar. Now it hardly ever happens.

**Playback**

- **No note hangs under a stretched clip.** In rare cases, when a clip was stretched to exactly where a note of the covered clip ended, that note went on sounding.

Songs you have already saved do not change until you regenerate them.

## 0.117.0

Different drums for every Afro House song, and a complete review of the program, looking for faults.

**Music**

- **Every Afro House song has its own drums.** The clap and the snare nearly always fell in the same places. Now each song chooses where they strike, among thirteen figures, and who plays them: the clap, the snare or both. The open hat and the congas change from song to song too, and one song in three brings in a tambourine or a bell. The last drop always has clap and snare together.
- **REGENERATE TRACK on the clap gives another clap.** In Afro House the same one often came back.
- **Techno and Electro House have different snares.** The turn of the phrase was the same in every song. In Techno the clap changes too: in one song out of two it is no longer on two and four.
- **In Jackin’ the drop opens the hats.** The open hat was the same in the verse and in the drops. Now it grows: one or two off-beats in the intro, three in the verse, four in the first drop and one more stroke in the last.
- **A part written again on its own stays the song’s.** In some styles the rim, closed hat, clap, shaker or tom changed a few strokes.
- **The lead is in tune.** In songs with scoops, the notes between one scoop and the next could sound up to 40 cents flat. It happened with plugins, with samples and in the exported MIDI, not with the built-in sound. Now every note sits at its pitch. Projects you already saved are corrected when you open them.
- **The piano’s pedal follows the hands.** In Soulful, Gospel, Deep House and Neo Soul the pedal was down nearly all the time: it filled the stop before the drop and blurred neighbouring chords. Now it only ties held chords, and lifts at the next stroke or where the harmony changes. Where a rest is written, a rest is heard.
- **Scoops follow the notes.** Move, transpose, shorten or delete a note in the editor and its scoop or vibrato goes with it.

**Playback and export**

- **Loops start with a single stroke.** At some tempos the first note of a loop sounded twice at every turn.
- **The metronome no longer skips.** Now and then a click was missing.
- **A track frozen twice plays again** when you unfreeze it.
- **A repeated bass note on the kick is no longer cut** as soon as it starts.

**Editing**

- **One knob, one Undo.** A click on a knob no longer takes an Undo step or clears Redo; one movement takes one step, everywhere.
- **Moving a section no longer covers the free clips** at the place it lands on.
- **Curves follow the clip** when you cut it, trim it or loop it.
- **DEVELOP is heard at once**, writes after the theme you started from, and tells you when the clip is locked.
- **Fitting the project to an audio file** now keeps the real tempo, even outside the genre’s range, and updates the clip’s length.
- **The circle of fifths recognises every minor scale.**

**Files and text**

- **Names with accented letters** read correctly everywhere, also when you relink a sample.
- **A name with a dot stays whole:** “Song v1.2” is saved as “Song v1.2.fga”.

The kick keeps its level and its figure.

## 0.116.0

- **The break sings the hook.** In the break the lead played more notes than in the drop, short ones, unrelated to the hook. Now it sings the hook at half the speed, with held notes, and closes on a note that rises towards the return. The way it says it changes from one break to the next.
- **The break’s melody is above the band.** The piano, the guitar or the pad covered it nearly all the time. Now, while the lead sings, the chords and the arpeggios go down below it, and come back up when it is silent.
- **The piano answers in the break.** Where the lead is silent for two bars, in the piano-led styles the drop’s riff comes back softly, on the chords of the break.
- **The verse has a tune of its own.** The lead came back with the same rhythm but other notes, and the second verse started over. Now the first phrase returns, in the second verse too, and only the way it ends changes.
- **Phrases end on a real note.** In verses, intros and outros the last note before a rest was often a click. Now it has its length.
- **Under the melody the piano is lighter.** When a chord strikes together with the lead, the voices above the melody are softer and the doubled octave is left out.

The kick keeps its level and its figure.

## 0.115.0

- **The hook is heard twice before it changes.** At the fifth bar of the first drop the same rhythm came back, but nearly always with other notes. Now, where the lead keeps the melody and the chords are the same, the first bar returns note for note. The variation comes later, once the tune is known.
- **Techno and Electro riffs go round.** The figure changed nearly every bar. Now the call comes back every two bars and only the answer changes.
- **Build-ups really climb.** The keys rose for three bars, fell back and started again, even right before the drop. Now the top voice climbs into the drop and never steps back by more than a tone. In long build-ups it may take breath once, half way.
- **Build-ups no longer sound alike.** Nearly all of them used the same two chords and the same bass. Now every song chooses its road to the dominant, the way the keys climb, their rhythm and how the bass holds its note. Afro and Latin keep their own bass and keys, Techno and Electro their own chord loop.
- **The long notes of the melody belong to the chord.** About once a song the lead stopped on a foreign note and did not resolve it. Now it goes to the nearest tone of the chord. Suspensions, appoggiaturas and the blue third stay, in the styles that sing it.

The kick keeps its level and its figure.

## 0.114.0

- **The last drop no longer goes silent in the same place.** In long drops the melody stopped at the twentieth bar in about half of the songs. Now no bar is empty in more than one song out of three. There is a new gesture too: the melody says two bars, listens to the answer in the third and closes in the fourth.
- **The phrases of the last drop are not the first drop's.** When a return was nearly the same, now it ends somewhere else in the bar, or goes on. Techno keeps its riff.
- **In Afro and Latin the congas answer.** Every time the melody of the last drop leaves room, the congas play its rhythm, on the high drum when it rises and on the low one when it falls. The other strokes of the bar become light touches. The clave does not change.
- **The answer can be recognised.** Keys and guitar kept the hook's rhythm, but sometimes changed its shape to avoid a clash. Now they choose the height where the melody stays itself. The other hand does not cover them: it holds three notes at most, all below the line.
- **The bass does not insist.** In some songs it repeated the same gesture five or six times, with a rest now and then. Now it changes across the rests too, and takes into account the bars it leaves to the drums.
- **A part regenerated alone is the song's.** Shaker, tambourine and congas could come back with one note more or less at the end of a section.

The opening hook stays the one you recognise. The kick keeps its level and its figure.

## 0.113.0

- **If the answer cannot play, the accompaniment stays.** With the answering clip emptied and locked, regenerating the other hand could leave two bars with no accompaniment. Now the other hand steps aside only when the answer is really there. If the player whose turn it is cannot play it, the other one takes it.
- **The band leaves the melody its semitone.** In Gospel, Latin House, Soulful, Deep House and Chill the piano or the guitar sometimes held a note a semitone from the lead's. Now that note moves inside the chord, drops out or gets shorter. Suspensions and appoggiaturas that resolve stay.
- **The rests of the last drop no longer always fall in the fourth bar.** The melody can stop at the end of the phrase, come in a bar later, or say one bar and wait for the answer. Two different songs nearly always breathe in different places.
- **Keys and guitar answer in more places and are easier to hear.** They open the phrase with the hook, or repeat the bar just heard. Meanwhile the other hand is silent, or only holds the chord under the answer.
- **Phrases that should go on do go on.** Some stopped halfway and stayed empty for two bars.

The opening hook stays the one you recognise. The kick keeps its level and its figure.

## 0.112.0

- **The melody of the last drop breathes.** In 0.111 it added notes in many places and never took any away. Now each return of the hook ends in its own way: it goes on, closes with two notes, or stops and leaves room. The drop nearly always opens by going on; the rests come further in, in places that change from song to song.
- **When the melody is silent, one hand answers.** The keys or the guitar take up the start of the hook as a line, and the other stays quiet until it has finished. Where the melody goes on instead, the guitar makes room for it. Two notes played together no longer pass for an answer. In Afro and Latin the room stays with the percussion.
- **The pad moves away from the melody.** A held note could stay a semitone from the pad, as at the end of a Funky & Disco song. Now the lead holds the note only while it is clean, and the pad takes another note of the same chord: the longer clashes are about half.
- **The bass breaks runs of equal accents** also where a light touch fell under the band's accent, above all in Jackin' House.
- **No notes out of the hand.** Now and then a stroke of the guitar or the piano had its top voice an octave or two above the others. Now it comes back to where the hand is.

The opening hook stays the one you recognise. The kick keeps its level and its figure.

## 0.111.0

- **The last drop goes on.** In two songs out of three its first four bars changed two notes at most from the first drop. Now the call stays and the answer develops: it carries the phrase on, moves it a step away, or climbs and comes home. It happens again at bar nine and in the last eight bars of the long drops, each time in another way. Techno keeps its riff.
- **The band takes the new answer up.** In about half of the songs the keys or the guitar play it with the melody, once. Afro, Latin, Techno and Electro stay as they were.
- **Gospel and Neo Soul do not always close on the same two notes.** The same fall could come back up to seven times in a song. Now after two times the melody goes another way, and later it may return.
- **The bass does not always make the same gesture.** In Disco it could answer the band thirteen times in a row in the same way. Now it remembers what it has just played: after two or three phrase ends alike it changes. Snare and conga listen to the notes the bass really plays.
- **More varied ways into the drops**, above all in Gospel, Soulful, Deep House and Chill: the songs whose drops all come in the same way are almost halved.

The kick keeps its level and its figure. With VOCALS PRESENT the melody of the last drop leaves the singer room and does not develop.

## 0.110.0

- **The bass plays with the band or answers it.** Since 0.109 the bass fell with the keys at almost every end of phrase, and the call and answer was lost. Now it chooses: together, or a moment later. In Soulful, Garage, Disco, Deep House and Chill it answers more often. Snare and conga leave it the room.
- **Every drop comes in its own way.** All the drops landed with the whole band on the first stroke. Now almost every song has a full one, usually the last; in the others the bass or the chord comes in right after the kick. Latin gets back the tumbao that enters off the beat.
- **The tune is one line.** Leaps wider than an octave were left where one section passes into the next. Now the pickup follows the phrase that is coming, and the check reads the line as it leaves in the MIDI.
- **The last drop answers in another way.** In one song out of four its first four bars were those of the first drop. Now the call stays and the answer ends on another note. In Techno the riff throws its last stroke up an octave.
- **Whoever takes the hook up says all of it.** When the call passes to piano or guitar on the fifth bar, it now starts on the beat and goes on to its last stroke off the beat.
- **The comp listens to the tune.** The keys played louder under the lead than in its rests. Now, under the melody or the singer, piano, pad and guitar step back, and in the rests they come forward.
- **Gospel and Neo Soul sing over the chord change.** The lead holds its note into the new chord and then falls a step. It happened less than once in two songs; now about twice a song in Gospel and three times in Neo Soul.
- **More tunes for nine styles,** and the phrases with a leap follow the rhythm of their own style: two songs of the same genre open alike less often.
- **Cleaner chords.** The pad hardly ever holds two notes a semitone apart now, and a held note makes room when the keys play right beside it.
- **The tune does not get stuck,** not even when the repetition runs from one phrase into the next.

The kick keeps its level and its figure.

## 0.109.0

- **The bass talks with the band.** At the end of a phrase the keys lean on a new stroke, and the bass often walked past it: in Neo Soul it was there one time in twenty. Now it moves its nearest stroke there, or lets go of the note it holds and answers, and a soft touch of the snare or the conga marks the same place. In Deep House, Neo Soul and Chill its short notes let go before the kick; the long ones ring on.
- **Electro House's last drop grows to its end.** It opened full and then stood still. Now keys and guitar change one phrase at a time around the riff, the bass throws its octave into the next bar more and more often, and for the last eight bars the ride takes the beat.
- **The second verse has lived.** In Techno and Electro it was the first one again, bass and guitar included. Now one stroke of the bass moves, always the same one, and keys and guitar develop. The riff stays.
- **No leap wider than an octave.** When the call of the first drop came back in the last one, it could land far from the notes around it. Now the whole phrase takes the octave that joins both sides; if none does, the line stays as it was.
- **More tunes for Garage, Deep House and Chill,** the styles whose openings were most alike.
- **The drop lands together.** In almost half of the drops the first stroke was missing the bass or the chord. Now the first stroke has them all, then each goes back to its figure. Techno keeps its riff bare over the kick, and the songs that open their last drop bare still do.
- **Two drops, two ways in.** The drops of a song were often reached through the same stop. Now every other one is reached another way: with the fill running over the bar line, or with the fill first and one beat of silence after it.
- **The parts change chord together.** When the keys push the new chord, the pad and the guitar let go of the old one or play the new one too. Where the push rubs the tune, the keys leave that note out.
- **The tune does not get stuck.** Where the hook said the same note four times, or swung between two, it now takes a step further. In Techno the riff stays.
- **Low chords open up.** Down low the pad and the guitar held two notes too close together, and the chord turned muddy. Now one of the two goes up an octave.
- **With VOCALS PRESENT the singer has an octave alone.** While the singer sings, piano and guitar stay under E5; in the free bars they come back to it and the answer is heard.
- **Date and time in every file.** Projects, MIDI, mixes, stems, presets and recordings carry date and time in their name, for example `Song_128bpm_Db_2026-12-23_18-05-42.wav`. SAVE keeps updating the same project; SAVE AS makes a new one.

The kick keeps its level and its figure. Where the stop before a drop is gone, it goes on playing.

## 0.108.0

- **Every style has its own tunes.** Several genres drew the hook from the same shapes: from the same seed, Soulful and Gospel could open the drop on the same rhythm. Now fourteen styles have phrases written for them: runs that climb in Gospel, long notes in Soulful, chopped cells in Jackin', wide leaps in Dance Stabs, threes over the beat in Afro. Techno and Electro House keep their riffs.
- **The guitar has a hand.** Strums often went the wrong way. Now they go down on the beat and up between the beats, like a swinging arm; in the busy styles they follow the sixteenths, and light upstrokes touch only the top strings. If you choose the strum direction, it stays yours.
- **The theme that changes hands is a whole phrase.** When the piano or the guitar takes up the hook, its notes are chosen by looking at the whole line: where the tune rises, theirs rises too. The guitar's other habits no longer cover it.
- **Techno's last drop goes somewhere.** The riff stays, while the keys and the guitar around it change one phrase at a time: a softer echo, a voice that rises an octave.
- **The promise is kept.** The hook announced in the break and the one that returns in the drop say the same notes. In the verses of the sung styles the piano comes in on time and asks the whole question, without losing its beginning. The reply of the last drop follows the direction of the hook.

Kick, drums and effects do not change.

## 0.107.0

- **The theme changes hands with its melody.** When the piano or the guitar said the hook in the lead's place, they repeated its rhythm, but often on a single held top note. Now they play the notes of the hook, with the chord placed underneath.
- **The lead answers according to how the question ends.** It nearly always came back on the same stroke. Now a question that ends early is taken up by a leading note, before the new bar; one that runs to the bar line is let finish, and the lead enters after a breath.
- **A hook that is easier to remember.** The second bar of the hook now usually takes up the rhythm of the first with other notes, sometimes holding or delaying the last one. The two bars together stay within an octave more often. In Afro and Latin the answer still follows the clave.
- **Hands, not a grid.** The piano played every chord at almost the same point, in every song. Now each song has its own players: one pushes, one sits on the beat, one lies back; one rolls the chord, another strikes it at once. The same notes of the figure always fall slightly early or late, and the phrase moves forward and settles at its end. The first stroke of a bar is never early, and the bass stays with the kick. HUMANIZE controls all of it, and at zero the written time returns. Techno and Electro stay machines.
- **The last drop no longer climbs always at the same point.** In Soulful and Chill each song chooses: halfway, a phrase later, or only the answers rise while the question stays at home.
- **Neo Soul: busy phrases flow.** The lead still sits behind the beat, but less so in fast passages, and at the end of a phrase it moves back towards the grid.

Kick, drums and effects do not change.

## 0.106.0

- **The second question changes hands.** Without a singer, the lead said the hook, rested for a bar and always came back on the fifth. Now in about one song in three of the non-electronic styles (Afro and Latin apart) the fifth bar of the first drop belongs to the piano, or the guitar, and the lead answers from the sixth. Where the lead is what carries on, it stays; in the last drop the tune always comes home.
- **The piano's answer is heard.** Where the lead rests and the piano replies, the guitar often struck the same instants on top of its melody. In that exchange it now moves to a lower register, or leaves out the voices that cover the reply, and plays lighter. In the rest of the drop it plays as before.
- **Accents that stand out.** Leaving room below the maximum had brought the strong strokes closer to the weak ones. In verses and drops the strong strokes of keys, bass and guitar now stay where they were and the others step back. Ghosts, muted strokes and the kick do not change.
- **The lead changes register by phrases.** A leap wider than an octave is smoothed by moving together the notes that lead to it, not a single one: the figure keeps its outline. In Electro House the riff's answer no longer falls among the bass notes, and in Techno and Electro the riff is never softer than the line that develops it.
- **The last drop climbs in Soulful and Chill too.** The second arc repeated the first at the same height. Without a singer, halfway through the last drop the tune now rises by about a third, then returns to where it began.
- **Neo Soul behind the beat.** The lead leans slightly after the grid, piano and guitar a little less; bass and drums hold the time.
- **GENERATE hears who takes up the theme.** When the hook changes player in the last drop, the choice tells apart the faithful return, the answer on the same rhythm and an unrelated line. In percussive riffs the rhythm still decides.

## 0.105.0

- **The hook comes back when its phrase starts again.** Without a singer, in nearly every genre the lead fell silent at the fifth bar of the drop, right where a listener waits for the tune. Now the head of the hook returns there with a varied ending, and the drop reads as question, answer, question, new answer. Techno and Electro House keep their own grammar.
- **The hook arrives in time.** In Afro, Deep and Soulful the first drop could wait until the fourth minute of a six-minute song. Now it comes around the second minute, a little later in the styles that build slowly, sooner in Gospel, Neo Soul and Chill. What stands before it gets shorter, by whole phrases: never the drop. A form you wrote stays yours, and the length you ask for is met.
- **Accents stay accents.** In the drops keys, bass and above all guitar reached the top of the velocity range and many strokes sounded all alike. The parts GENERATE writes now leave room above themselves: the strong strokes stay stronger than the others. The patterns you choose play as you set them.
- **Stabs with a body.** In Jackin' House, Jackin' Piano, UK Garage and Dance Stabs many chords lasted less than a thirty-second note. A strong piano or guitar stroke now lasts almost a sixteenth, never touching the next stroke nor the rhythm-only end of the outro.
- **Every song has two drops at least.** About one song in three said its hook in a single drop and ended, above all in Afro, Soulful and Chill. Now the hook always returns in a second arc, after the verse comes back or a second break, and the groove breathes between two drops. The average length does not change; the forms you wrote stay as they were.
- **The hook opens the drop whole.** In about one drop out of five the tune came in without its first notes, right at the most awaited moment, and was heard complete only eight bars later. Now the first phrase is whole.
- **A hook one can sing.** The tune could jump more than an octave, sometimes twice running. Now no step is wider than an octave, but for very rare cases, and after a leap the line turns back by step or bounces to the note it left. Rhythm and repetitions stay.
- **One hand on the guitar.** The same chord struck again moved a voice by an octave from one stroke to the next: in Disco House one time in two. Now the guitar picks one position per chord and keeps it for the phrase. In the piano of verses and drops the loudest note is the top one, except in the electronic styles.
- **The last chorus comes in full.** In one song out of three the last drop opened without harmony for four bars. Now only some songs in the club styles do (Deep, Jackin', UK Garage, Afro, Techno, Electro House).
- **The last drop has the whole band.** In nearly every non-electronic style the guitar was silent for the first eight or twelve bars of the last drop, which was emptier than the first. Now it comes in with the others and goes on where it had stopped the first time.
- **With a singer the riff stays whole.** In the singer's pauses the lead lost every note off the beat: in Techno one note was left every two bars. Now those pauses carry the complete figure, in every style.
- **GENERATE recognises who carries the theme.** Lead, piano and guitar are compared on one scale: four lead strokes on one note no longer hide a piano riff. A figure counts when it comes back after two bars or more, on any instrument and even if it changes hands in the last drop; the same figure upside down, or an accompaniment that repeats, does not.
- **The last answer is heard to its end.** The choice hears when the tune of the last drop dies on one note, in the middle or at the end. A theme that comes back as it was is fine when the rhythm section changes under it.
- **Latin House:** when the rim plays the rumba clave, lead and guitar lean on that one and no longer on the son clave. The guitar follows the clave also when it comes back in the middle of a section. With a singer, a note moved onto the clave no longer enters a sung bar.
- **Listening lab:** the bars and minutes left to rewrite are written for every version, and an empty field is not a zero. The comparison with a previous version uses the songs that version really wrote, checks that the files were not touched, and keeps isolated rounds apart from studio use.
- The kick does not change. Saved songs do not change until you generate them again.

## 0.104.0

- **With a singer GENERATE hears the hook again.** It looked for the tune only in the first two bars of the drop, just where the voice sings: every version seemed to have no hook and the melody no longer counted in the choice. Now it looks where the tune is played: after a late entry, in the bars the singer leaves free, in a three-note riff that comes back, or in the piano or the guitar when the lead is silent. Without a singer the choice changes little.
- **A theme is more than its rhythm.** To recognise the hook in the verses GENERATE also compares the outline of the notes, their lengths and the ending. For a stab on one or two notes the rhythm is enough.
- **The last drop is heard to its end.** The comparison with the first one also reads an answer in the middle and the cadence, not only the first eight bars.
- **Percussions that answer.** Leaving room is no longer enough: what counts is an answer that comes at a distance one can recognise. In Techno the drum phrase is read over eight bars, and a repeat that prepares the change is not a fault.
- **The project's locks are not faults.** A locked part that is missing or rubs comes back the same in every version and no longer weighs on the choice.
- **A stricter listening lab.** It remembers songs as the app does, tells notes, tempo and MIDI events apart, refuses an incomplete sheet, counts preferences style by style and measures how much is left to rewrite.
- The notes the engine writes do not change, and neither does the kick.

## 0.103.0

- **GENERATE works aside.** The six versions are written on a copy: the window stays free and the open song does not change until the new one is ready. **Escape** stops it. If you edit something meanwhile your song stays, and a message says so. UNDO always brings the previous song back, plugins in place.
- **Another version of the same song.** In the menu beside GENERATE SONG, **ANOTHER VERSION OF THIS SONG** plays the versions that were left aside, best first, until you change the song.
- **A choice that hears more.** A fault (a missing bass, an empty bar, a note that rubs and never moves) rules a version out; everything else is taste, weighed differently for each of the 16 genres and for the song's character. GENERATE now reads how long notes last and not only where they start, real silence, the lead's register, all the drums phrase by phrase, how the bass crosses the kick, the voices that resolve and the ones that rub, and three kinds of hook: the riff that insists, the open phrase, the line you can sing. A drop may be barer than its verse and still land.
- **Songs further apart.** The comparison with the last eight covers the whole song: chord path, break, entries, last drop. The same song in another key counts as the same song.
- **Keys and guitar leave the melody its register**, or the singer's, in verses and drops. The semitones that stayed against the lead are almost all gone.
- **Gospel, Soulful, Neo Soul, Chill:** the piano's inner voices hold a note back and resolve it by step onto the chord.
- **Piano House, '90s House, Dance Stabs:** the piano's second phrase answers the first instead of copying it.
- **One swing for all.** Lead, keys, guitar and hats carry the same swing in Piano House, Jackin' House, UK Garage and the other genres that swing. The lead often stayed straight before.
- **Jackin' Piano:** short and held notes answer each other, phrase by phrase.
- **Disco House:** the guitar no longer stops for whole bars in the drops, plays softer where the bass syncopates and stays above it.
- **Afro and Latin House:** the percussion's soft strokes no longer cover the bass's syncopations. In Latin the guitar marks the clave better at the edges of the sections.
- **Techno:** bass and shaker loop over eight bars and one thing at a time moves. **Electro House:** the bass answers the riff every sixteen bars.
- **Deep House and Chill:** in the last drop the loop sometimes changes one chord every second time round.
- The kick does not change.

## 0.102.0

- **Order under the theme.** When the band states the hook, keys, guitar and lead could strike the same off-beat 16th together, mostly in Disco House. The limit of two parts at once (three in Afro and Latin) is now checked again on the finished parts, theme and phrase endings included.
- **The accent at a phrase end also reaches the last bar of a section**, when the band makes no stop, breath or gap there.
- **Latin House:** when the lead recalls the hook in the verses, the notes a 16th beside the clave move onto it.
- **Afro House: a clap that leans.** It used to beat straight. Now most songs give it one of two figures: the 3+3+2, denser in the drops, or beats two and four with soft strokes between them and a small roll before beat four every four bars. One song in five keeps the straight clap. The soft claps fall a touch late, and the rim answers the conga in its gaps instead of striking with it.
- **The hook comes home whole.** In about one song in six the last drop opened with a note less, or another note, than the first. Over the same chords it is now the same phrase.
- **Build-ups that fill to the end.** In Jackin' House, Afro and Latin the last quarter used to get thinner; now the closed hat or the shaker fills it with soft, rising 16ths.
- **More different hooks.** GENERATE compares hooks that are really different from each other and no longer always takes the first by score: among the equally good ones the song's seed decides.
- **The verse stays below the drop** in the finished song too: in every genre the drop strikes at least as many attacks a bar as the verses.
- **The piano that leaves the root to the bass** does it only in the bars where the bass really plays it.
- **With a singer** keys, guitar and pad no longer step back by one fixed amount: fully in the middle of a phrase, a little less as it opens, about half where it closes.
- After GENERATE SONG the status bar says how many versions were compared and how long it took.
- The guide explains what GENERATE decides by design: the still kick, the parts together on an off-beat, the harmony that grows, the hook announced in the build-up.
- The kick does not change.

## 0.101.0

- **Afro and Latin keep the hook alive too.** Outside the drops the lead used to improvise around another figure. Now, where it already plays, it says the drop's hook again: its head late in the intro and as the outro opens, the whole call in the verses and in the breakdown, and the answer in the breakdown and from the second verse. Montuno, guitar and percussion stay whole.
- **A singer with phrases of varied length.** Right-click VOCALS PRESENT and choose **Phrases of varied length**: one to three bars sung, a breath, another phrase, with the eighth bar always free. Sung styles tell longer lines, Deep and Afro leave more air, Jackin' and the electronic styles speak in short calls. The second verse is not sung over the first one's plan. It is the choice of new projects; saved projects keep theirs. The same menu lists the bars to sing in the selected section.
- **Latin House:** writing the guitar again alone, without changing anything, returns the same guitar. In more than one song in three some chords of the drops changed.
- **Gospel:** the bass written again alone no longer holds a note of the intro longer than in the song.
- The kick does not change.

## 0.100.0

- **GENERATE chooses.** For each new song it writes six and keeps one: it leaves aside those with a weak hook, a lead that never rests, a bass that doubles the piano, a drop thinner than the verse or parts that rub, and among the good ones it prefers the one furthest from the last eight songs you generated. It takes about half a second. The same seed still writes the same song; APPLY, NEW FEEL, a locked part and a saved project never go through the choice.
- **One idea through the song.** The hook's rhythm and outline now pass through the band: a fragment at the end of the intro, the whole call in the verses, played by the keys or the guitar and by the two together from the second verse, a memory in the outro. In Techno and Electro House the held chord of the breakdown turns into the riff that is about to return. Afro and Latin keep their figures whole.
- **The first drop opens on its hook.** In some songs, mostly Soulful, Deep and Neo Soul, the melody came in only at the fifth bar.
- **The last drop comes home, then goes on.** Its first bars return to the piano of the first drop, then it develops. It used to be almost another piano.
- **The piano has a player.** One of four hands per song, chosen by the seed among those that suit the style: one that sustains, a percussive one, one that says the chord with its third and seventh and leaves the root to the bass, one that sings a second melody on top. Electronic styles, Afro and Latin keep their writing.
- **The harmony grows.** From the second verse on, the last chord prepares the return to the first (a dominant, in Gospel and Neo Soul also a slide from a semitone above or a ii-V). Deep, Chill, Afro, Latin and the electronic styles keep their long still chords.
- **With VOCALS PRESENT** the drop's hook moves into the bars the voice leaves free, where a stray note used to remain: three free bars in four now hold a phrase, two in five before. In the second verse the keys or the guitar answer in place of the lead.
- **The bass breathes.** In driving, aggressive and syncopated songs, in the eighth bar of every sixteen it leaves the second half of the bar to the drums and comes back on the off-beat.
- The kick does not change.

## 0.99.0

- The accent at a phrase end now reaches the band. In the bar that closes a phrase the keys and the guitar often lost the new stroke, mostly in the middle of the bar, because the rhyme with the opening bar wrote over it. Where it is missing, a stroke already there now moves to it: the bar gets no busier. In two-bar phrases the turn comes every four bars, so it does not become a new loop.
- With a singer, keys and guitar close their phrases in step with the band's accents.
- In the verses keys and guitar no longer play busier than in their own drops: they let go of ornamental 16ths. You hear it most in the Disco House guitar.
- Techno and Electro House: ten rhythms for the riff, four before, and the answer ends its own way (a breath, an early note or a pickup).
- Jackin' House, Afro and Latin build-ups: the percussion is no longer all there from the first bar. The groove opens it, the Afro and Latin shaker joins at the second quarter, tambourine, ride and bell at the half. Latin's clave and Jackin's shuffled shaker are there from the start.
- After a tempo change, APPLY writes the lead's vibrato again at the right speed.
- The kick does not change.

## 0.98.0

- A secondary accent can change at phrase endings in verses and drops. The band shares the turn according to the song’s character and style. The kick keeps its pattern.
- In drops the lead can recall the accent in its reply while avoiding clashes with the accompaniment. The opening motif stays intact.
- Includes the 0.97.0 changes to intros, hats, snare, breakdowns, fills and melodic connections.

## 0.97.0

- The opening differs from song to song. Every song used to start on the full kick and bring the whole band in on the same bar. Now:
  - the kick is there from the first bar or comes in after 4, 8 or 16 bars, over hats and keys (in Afro and Latin over the hand drums): seldom in Jackin and Dance Stabs, often in Afro, Latin and Disco, never in Techno and Electro. It waits only as long as another part keeps the count and something sounds under it, so an intro is never empty. Keys that open alone play in the foreground, each chord held to the next;
  - two harmony parts no longer enter together where there is room: the second comes in four bars later. Sometimes the clap or the open hat announces the band;
  - the kick's level and pattern in the rest of the song are the same as before.
- The played hi-hat, in Soulful, Deep, Gospel, Disco, Neo Soul and Chill: the inner 16ths no longer vanish under the 8ths, and three bars in every eight change a single light stroke. Bars identical to the one before go from almost nine in ten (Soulful, Deep, Disco) to about two in ten.
- The snare of Neo Soul and Chill: between the two backbeats, which stay as they were, it plays a four-bar figure of soft strokes, the song's own. Every bar used to be identical.
- The breakdown sings. When the kick leaves, keys, strings, guitar and melody step forward instead of playing softer than everything else, and they grow to the return; hats and shaker rise in the second half. The mids now sit about 5 dB under the drop, almost 10 before, and the highs climb towards the return, where they used to fall. Where held chords already filled the break (Deep, Gospel, Garage, Chill) the lift is smaller.
- Fills are rarer, so they count more. Inside a section the groove holds: at a phrase end a one-beat pickup or nothing, every sixteen bars half a bar at most, the whole fill only before a section change. The kick keeps its beats through every phrase and stops, at most, for half a bar every sixteen.
- The melody is a line, not a row of cues. In the drops a leap of a third or a fourth that waited a beat is joined by the neighbouring scale note, and every phrase lands on a held note, for as long as the chord carries it and leaving half a beat to breathe. Electronic riffs, cut-up hooks (except their last note) and a lead that answers a singer stay as they were.
- APPLY of the closed hat alone: in the build-ups and in the closing bar of some verses it no longer writes a different part from the song's.

## 0.96.0

- The song's character: every song has one intention, drawn from the seed among those that suit its genre (driving, aggressive, relaxed, syncopated, minimal, elegant), and the whole band reads it from the first bar to the last:
  - the writing: around the song's rhythm cell the bass, keys and guitar let go of the ornaments outside it, strike the inner beats early together, or strike its empty 16ths again. The design repeats every two bars, so it is a figure and not an accident. In Piano House, Piano Jack and Garage a minimal song strikes 9.8 attacks a bar, a driving or syncopated one 14.4;
  - the accents: every instrument, drums included, leans on the same 16ths, more where the song is tenser;
  - lengths, tension, how often the changes are pushed and the gesture into a breakdown (the stop or the held chord) follow the character; relaxed and elegant songs play keys, guitar and bass slightly behind the beat;
  - unchanged: the kick, the snare on two and four, the jack hi-hat, a groove you chose, the Afro and Latin montuno and guitar figure, the written dialogue between keys and bass in Soulful and Disco.
- Keys and guitar: no more double strokes, the same chord struck twice a few milliseconds apart, heard as a click (mostly in Piano House and Piano Jack): from 2294 to 0 over 96 songs.
- APPLY and NEW FEEL: the guitar decides where to rest reading the keys' pushes the same way before and after they are written; an overlapping note no longer makes the part be written again. GENERATE and APPLY are identical on 128 songs out of 128.
- The pianist: two hands, not one block, in the verses and drops of every genre except the electronic ones and the montuno:
  - the hands part: on an off-beat that would repeat the same chord, the right hand plays alone while the thumb keeps ringing, or the left hand alone with its two low voices. The beats, the song's accents and every new chord stay whole;
  - an inner voice moves: when the chord comes back, a middle voice leans on its neighbour (sixth, ninth, fourth) and the next chord takes it back. In breakdowns the long chords do it halfway through;
  - the left hand leads into the next bar with a single note, seldom in the first verse and often in the last drop;
  - the top note sings and the middle voices make room for it;
  - the same chord struck again unchanged inside a bar goes from 24% to 15% of the attacks on average. In Techno and Electro the stab is still a loop, but every four bars its last hit is inverted.
- The rhythmic intention grows with the song: the first verse states the cell almost bare, the last drop plays it whole, with more pushes and restrikes from bass, keys and guitar.
- The last drop is the biggest: with two drops or more, the last one opens a layer that was not playing there (the ride on the off-beats; a tambourine or shaker in the softer genres) and the pad doubles its top voice an octave up. The first and the last drop used to be almost the same. The kick does not change.
- The hook is auditioned: the song writes four and keeps the one that scores best on criteria declared per family (an answer on the same rhythm, a single peak, a singable range, a leap turned back, a breath, an ending on a stable note). The two-note pickup that opens the drop now comes back at the eight-bar returns too: the hook re-enters from its own attack in 28 long drops out of 74, it was 19.
- The drop's motifs through the rest of the song: piano and guitar trade them in the verses, breakdowns develop them, returning drops start again from the hook. The bass replies in Deep House are better shaped, and rolled chords stay rolled.

## 0.95.0

- A groove you chose versus one picked automatically: the project now tells the two apart (and saves it). A groove the generator took from the library is shaped like the rest of the band (transitions, verse rhyme, phrase comping); a groove you chose from the panel, the menus or the steps stays untouched.
- The bass stops with the band in the held styles too: the clash with the keys had been blamed on the gesture, but the real cause was the end-of-section fills, already excluded in 0.94.
- The drop fill follows the plan: how much the verse is thinned depends on the planned density of the song's verses (factor 0.7 to 1.15), computed from the plan only, so it stays stable when you regenerate one track or section.
- The electronic call (Techno, Electro) gets an accent profile per song: on the downbeat, on the off-beat, flat machine or swelling, picked by the seed.
- Interlock floor on a single part: re-evaluated and left out, because it would depend on the other tracks' state and change when you regenerate only one part.
- The kick velocity stays as it is in every genre.

## 0.94.0

- Transitions with variation:
  - into a breakdown the band picks one gesture per line from the seed: a stop on the last two beats, a stop with one short keys stab on the last 8th, a short stop (the last beat), or the chord of beat three held to the line (favoured in the held styles, only when one chord sounds there). The bass (outside the held styles, where the keys answer its line) and the lead stop with the band, but the lead keeps a pickup into the next section. The drums keep their part (the kick is never touched);
  - into a verse or a drop: half the lines the pad and the guitar breathe, a quarter the whole band breathes (keys too where they do not push), a quarter runs straight through;
  - Techno and Electro now included (they were excluded before).
  - Transitions run in the global-feel APPLY too, and the section-end fills no longer step into the band's gesture.
  - A part playing a chosen groove (yours or a library one) keeps its part.
  - Test: no new attack on the last beat before a breakdown in all 116 measured transitions.
- Verse rhyme: only on a guitar that comps, never in sung bars (the band is already lighter there). New test: where the opening and closing bar share an attack, the closing bar takes up the opening in 77% of phrases (threshold 70%). The plan's phrase length can now be read from outside the engine.
- Latin bell: four figures, one per song, and the order of the two bars follows the clave direction read from the rim (3-2 or 2-3).
- Last tables on the old row: Techno and Electro no longer use the generic random progression but their own vamps (Techno hypnotic on one or two bass notes, Electro four-chord minor turns); own harmonic entries for Techno, Electro and Latin. Declared: the plugins' groove libraries have no Techno, Electro or Latin categories, so those genres never take another genre's groove. The sister-row test now uses notes only (attacks of every part, bass and lead intervals, no scale or chords): 25 of 30, threshold 4 in 5.
- Drop by construction: the drop target is declared in the song plan (1.03 over the verse; Deep and Chill 1.00 because they breathe) and the test reads it from there. Verse thinning is verified after every step, up to six steps, until the target is met (Chill minimum from 0.982 to 0.98, within the 0.03 tolerance). Not adopted: fill proportional to the gap, because it would depend on other tracks' state and make a partial regeneration differ.
- Signature born whole: the answer gives each note the cell accent nearest to the figure's time (no longer by index); the first note of head and answer keeps the figure's degree and only moves if it is an avoid note on a strong beat. Exact signature 0.92, shape 0.96, full recall 0.86.
- Bends: new test, APPLY and regenerating the keys give the lead's bend lane back unchanged, and every scoop belongs to a long lead note.
- Not adopted: an interlock floor of one part (it would change the guitar when only the keys are regenerated; the ceiling is declared in the guide). Kick per genre: no, by choice (constant velocity).

## 0.93.0

- Phrase-written verse comping: after every pass that thins, trades or makes room, the closing bar of each verse phrase (length from the song plan) takes up the opening bar's comp rhythm, on keys and guitar. It only removes whole attacks (never a voice), only when an attack in common remains, and beat four stays free because it leads into the next phrase. Measured rhyme went from 47% to 52% of attacks; in the held styles (sung, pulse) the keys stay with phraseComp, Afro and Latin on the montuno.
- Whole-band transitions:
  - into a breakdown from a verse or a drop: keys, guitar and pad stop together on the last two beats; the bass stops with them in the styles that use the stop. In the held styles (sung, pulse) the chord on beat three rings up to the line. The band is now silent or holding in 101 of 129 cases (4 before), with a new test;
  - into a verse or a drop: the pad breathes on the last 8th and the guitar leaves that 8th to the keys' push and the bass pickup, then the new section lands together on the one.
  - Afro and Latin keep the groove running through the line.

## 0.92.0

- Phrase-written comping in the drop too: in every four-bar phrase the closing bar takes up the comp rhythm of the opening bar (never thinner). Drop phrases rhyming on the keys went from 7% to 17%; the verse is unchanged.
- Band transitions: where a verse, a drop or a breakdown runs straight into a verse or a drop, the bass leads the band across the line on the last 8th. In the stab and chopped styles it plays the new section's root (together with the keys' push), in the others its fifth. The pickup is skipped where it would rub a semitone against the chord being left. Afro and Latin stay on the tumbao. It now happens on 61 of 80 eligible transitions (new test: at least half).
- Vocal dramaturgy: in sung bars the band steps back most in the first verse (-10), less in later verses (-7) and only a little in the drop (-5, the chorus rides on the full band). In the free bar right after a sung phrase the band answers a little louder (+4).

## 0.91.0

- Genre rows everywhere: besides the engines, progression presets, bass lines, progression tables and swing now have their own rows for Techno, Electro House and Latin House (they used to inherit Dance Stabs and Afro). New presets "Phrygian Deep", "Late Night", "Latin Harmonic" and bass lines "Deep House Root", "Speed Garage Octaves", "Garage Skip".
- Latin House: a mambo bell is written in the cowbell of verse and drop (two-bar 8th pattern, last bar free); it is rewritten only when the clip is empty or already ours.
- New sister-row distinguishability test (Dance Stabs/Techno/Electro and Afro/Latin): drops are told apart by their attack profile in 90% of the measured cases (27/30).
- Drop proportional to the style: Deep and Chill breathe (not thickened, drop ≥ 0.97 of the verse, declared in the test), Jackin', Garage, Disco and electronic styles re-strike little, the others more. Guitar and string answers never run past the next note; no song-wide budget, so regenerating one track or section stays stable.
- Iterative verse thinning: at most a third per step, three steps, the target recomputed each time (a drop close to the verse could cause an outsized cut).
- Signature at origin: the hook answer is anchored to its first writing and guide tones are a declared part of the signature (written at origin, not corrected on returns).
- Interlock: the ceiling (two melodic parts on the same 16th, three in Afro/Latin) is documented in the guide; a floor of one part is not adopted because it would change the guitar when only the keys are regenerated.
- Electronic call written in rhythm too: Techno and Electro use their own rhythm cells (pulse and stab) with written accents (first note, beat, 8th) and four contours per genre.
- Band breath every 8 bars: a chord held across the boundary is closed half a beat early and re-struck on the boundary.
- Vocals: with a vocal track present, keys, guitar and strings play softer (-8) in sung bars of verse and drop.
- Comping measured: new test, keys or guitar strike in at least 9 bars out of 10 of every verse and drop (average 0.99, minimum 0.93).
- Not done yet: phrase-written comping (only measured for now), band transitions between sections, vocal dramaturgy. Kick per genre is deliberately not implemented (constant velocity).

## 0.90.0

- Genre rows in the engines: Piano, Guitar, Lead and Drums write their own grooves, riffs and beats for Latin House (montuno, tumbao, octave triads), Techno (dry offbeat stabs, a hypnotic arp, a straight four with rolling 16th hats and a rim instead of the clap) and Electro House (stabs and power hits in 3-3-2, clap and snare on 2 and 4, offbeat open hat). Techno and Electro used the Dance Stabs row and Latin the Afro row; library presets and the arranger's tables stay by family.
- Guide tones on the chord changes: a strong hook note on the root or fifth right where the chord changes moves to the 3rd or 7th within a tone (drop: from 32% to 50% of the notes on changes; verse unchanged at 50%).
- The memorable-leap hook figures rewritten: they start and land on the third (a sixth up then down by step, a repeated sixth, the pulse on the sixth, a sixth landing on the tenth) instead of the root and fifth.
- A closed drop in every song: the drop strikes at least as many attacks a bar as the verses in every song measured (the worst was 0.99). In every drop the guitar answers a short chord with the same chord an 8th later, and most held chords are re-struck on the offbeat (decided 16th by 16th, so regenerating one track or section gives the same result); never across a chord change, never as a third melodic part on the same 16th.
- An anchored signature: at the hook's recalls the answer is no longer corrected note by note onto the chord; its first note moves and the others keep their intervals. Exact answer recall went from 0.85 to 0.88 (contour from 0.93 to 0.96). New test: head and answer return with exact pitches and rhythm at most recalls, in every genre (Latin, Techno and Electro included).
- Bends by identity: a scoop follows the long note of the same pitch it was written for (within half a beat), not just the nearest one; clips kept by the cache were checked to keep their own bend lane.
- Techno and Electro: the riff's call takes its contour from the pool (pulse for Techno, stab for Electro) over the engine's rhythm; the answer has four forms per song (sequence up or down, inversion, retrograde).
- Afro/Latin interlock: the snare and the closed hat count in the rhythm section too (declared ceiling, never fewer than two parts).
- Hook pools: a second leap figure per family (a falling leap, always on guide tones). Line against the real bass: on a drop chord change, a lead note an octave from the bass moves to the third. In the lift the piano holds the dominant pedal with the bass.
- Vocals subordinate instead of switched off: the hook's return, the Latin anticipation and the buildup preview play in the bars the voice leaves free (the preview softer).
- The band breathes at the form: at every eight-bar boundary in verses and drops, keys and guitar release the held chord an 8th early.
- Buildups vary per seed: the snare roll (three curves) and where the closed-hat 16ths come in change from song to song.
- Clave: the mask uses the son clave's five strokes (3-2 or 2-3, as the rim plays it) and short sections read it over the whole song; the lead can move short notes onto the stroke too. New independent son-clave test (at most one attack in ten rubs a 16th). Conga ghosts in the Latin lift never land a 16th from a clave stroke.

## 0.89.0

- A wholly composed signature: the hook's opening answer (the bar every recall brings back) grows from the head, one form per song (a sequence a third up or a step down, the inversion, the retrograde), and closes on a chord tone; the inner development takes another form. Recall unchanged (head 0.93, answer 0.84).
- A written electronic hook, not a sampled one: the riff's answer bar is composed from its first (a sequence a third up or a step down, one choice per song, the last note on a chord tone); the engine's second bar stays the development between the heads. The first drop carries the composed answer too. Techno and Electro recall 1.00.
- The bend follows the played note: scoop and vibrato move onto the performed onset after the performance, the recalls and the pushes (they used to stay on the written onset); a bend whose note is gone leaves.
- Guide tones in the drop too: long arrivals on the root or fifth move to the 3rd/7th outside the hook's two bars.
- A fuller drop in true attacks (a chord counts once): the drop fills first (held keys and guitar chords struck again on the off-beat 8th), then the verse thins; Techno and Electro too. The verse's drums breathe: closed-hat and shaker 16ths and soft snare ghosts (not where a clap doubles the snare) thin when the verse's rhythm section is busier than the drop's. Drop/verse in attacks ≥0.99 in every genre (the test asks ≥0.98 of every song).
- Latin clave from the pattern: the mask is what the rim repeats in half the two-bar cycles, not every stroke (fills and extras no longer widen it).
- Absolute phrasing by construction: each lead phrase takes the median level of what it receives and the curve's shape replaces the notes' own differences, so re-phrasing a phrased line leaves it unchanged; the per-section level (verse back, final drop forward) is applied once, with the energy curve.
- Interlock with the singer and in the electronic styles too: the ceiling on melodic parts sharing an offbeat holds everywhere (vocals or Techno/Electro/Dance Stabs used to switch it off); the lead line stays the guide and gives up no attacks.
- Hook pools with memorable intervals: one song in four takes its family's figure with a characteristic leap (up a fifth and down by step, a repeated fourth, a pulse on the fourth, the anthem's fifth).
- Structural breath: where a note runs legato into the two-bar phrase boundary and the next one starts there, it ends an 8th early; pickups and long notes held over the bar line keep their length.
- The build-up previews the final drop: two bars before the last drop the lead quotes the opening of its hook (the first two beats, softer), then rests until the pickup.

## 0.88.0

- Steady kick velocity: on the beat the kick no longer follows the energy curve or the engines' variations; it only changes in buildups (rolls and crescendos) and on off-beat hits.
- No collapse between the last drop and the outro: the outro's level starts from the drop's and falls gradually; its first eight bars (half of a shorter outro) play with the whole band and the drop's groove (drums, Latin percussion, keys, guitar, lead), then the outro thins phrase by phrase; in the club genres the last eight bars stay the rhythmic mix-out.
- Electronic hook: in drops in another key the riff is transposed instead of skipped, and weak notes that rub against the chord move to the neighbouring scale degree.
- Latin: the lead sits on the clave. A lead attack a 16th beside a clave stroke (3-2 or 2-3, as the drums play it) moves onto the stroke when the lead is free there: attacks on the clave go from 24% to 35%, those a 16th off from 17% to 6%.
- Two-bar electronic hook: every sixteen-bar head of every drop brings back the first drop's call and answer, the phrases in between only the call (the answer used to change every phrase). Answer recall: Electro from 0.26 to 0.97, Techno from 0.56 to 0.81.
- One recall system: a recall's answer stays the song's (the head guard used to replace it with the answer composed for that phrase, and a rule turned it on every repetition). Exact answer recall on average from 0.69 to 0.85, contour from 0.78 to 0.94; the head stays at 0.94.

## 0.87.0

- Lead phrasing as a function of the phrase: the dynamic curve follows time and pitch toward the peak (not the note's index), a breath before the peak and a softer last note, each section's base level from the song plan, short one- or two-note answers stand out instead of being lowered, a phrase that would clip at 127 moves down as a whole, and the vibrato rate is 5.5 Hz at any tempo.
- A harmonic line, not the nearest tone: on a chord change the lead keeps a common tone, otherwise prefers the new chord's 3rd or 7th and contrary motion to the bass; the last change of a phrase aims at the 3rd (or the root). Long root or fifth arrivals on a change move to the nearest guide tone (one in two).
- The hook's inner answer is composed from the head: a sequence (a third up or a step down), its inversion, a fragment of its opening, or its retrograde.
- Build-up archetypes for the whole band: in the riff preview the bass plays the drop's first-bar rhythm on the pedal, in the drop-out the bass and the kick leave the last two bars to the roll and the pickup; Afro and Latin lifts thicken their congas with growing ghost strokes.
- With a singer: the verse phrases in twos or fours (no longer always four), and in the sung chorus the lead's inner statements step back (two notes of the head, then the answer only).
- The drop is the fuller section by what plays too: when the verses play more attacks a bar than the drops, the verses' keys, guitar and pad let off-beat attacks go (sixteenths first, a third of a take at most); under the lead in a drop the guitar keeps its figure's eighths instead of one held chord. Tested per genre and per song.
- Verse tessitura keeps the harmonic line: a 3rd or 7th moved by the register shift lands on the nearest 3rd or 7th again (verse notes on chord changes: guide tones from 46% to 55%).
- The harmonic push across a section line leaves out any voice a second away from a note the pad, guitar or lead still sounds there; with fewer than two voices left it does not happen.
- With a singer, the verse's first lead answer (third bar) opens with the chorus's gesture.
- One recall policy: every recall of the hook brings back both bars, head and answer; development lives in the inner statements. Tested on the answer's contour after the whole pipeline.

## 0.86.0

- Lead phrasing on a scale you hear: about twenty velocity steps from passing notes to the phrase peak, stronger bar accents, a 40-cent scoop into long sung notes and a vibrato growing from 16 to 32 cents. It is written on the written grid before the performance (every scope and NEW FEEL phrase a take the same way), a tie never holds a note into a chord it clashes with, the bend lane it writes is marked as its own (a lane you drew is kept, its own lane is cleared when the line stops bending), and under a singer the lead accompanies (smaller arc, no ties, no bend) in the sung sections only.
- The pass order is a contract: the drop's silences are decided after every pass that writes the hook, the hook's call is guarded last (a head note moved by less than half a beat returns to its onset), and Techno/Electro have one repetition system (the electronic hook, no hook stamp on top). The once-per-song gesture is now a band-only eighth bar in a later drop, before the hook returns.
- Hook pools: seven figures per family (56 hooks), sung heads that also fall, leaping stab figures; Techno/Electro riffs settle their strong notes on the chord they meet.
- The verses rotate the hook material in an order that starts where the song's plan says, and a verse the plan gives to the keys or the guitar is theirs (the lead no longer opens it with the hook).
- Whole-phrase comping also for two-bar phrases and on the guitar where the style comps on it (not in Afro and Latin, where the figure is the groove), only under one chord, voiced from a real chord, never over a pattern you chose.
- Determinism declared for MSVC too (/fp:precise); the GENERATE cost budget is one second.
- Every genre starts on its own harmonic rhythm: a new Deep or Chill project is born with two-bar chords, Afro and Latin with half-bar chords, the others with one chord per bar (before, all were born at one bar). The piano that drops a note clashing with the bass decides on the written grid (onset and length), so NEW FEEL never adds or removes a voice.
- The song plan is computed once per form and reused by the twenty or so passes that read it; FGA_PASS_TIMING=1 prints each pass's cost.
- The drop is the peak in every song, not on average: it plays at least 6% above the verse before it (in a one-drop song it stayed at the verse's level). A test checks it song by song in all sixteen genres.
- The cross-platform fingerprint covers all sixteen genres with two seeds each.
- With a singer the lead keeps the verse's tessitura: its answers between the sung lines sit under the chorus (notes above the chorus's top: from 71 to 2 in about 600) and close on a chord tone.
- The verse tessitura no longer only moves down: a verse buried far under the chorus rises by diatonic sequence, always under its top (verses more than an octave under the chorus: from 19 to 1 in 150).
- The hook's signature is two bars: every drop phrase opens with the song's head and answer (the variation is in the inner statement, later drops included), and the answer is guarded like the head (it returns to its pitch unless that rubs a semitone against the band). Second-bar recall across drop phrases: from 0.48 to 0.70; the head stays at 0.93.
- Note targets planned before the cells fill the melody: a guide-tone line runs through the chord changes (a common tone, else the nearest step), the note on the change takes it and the weak note before reaches it by step. Non-chord notes on changes in the written melody: from 91 to 38; the counterpoint fixes 94 instead of 114.
- Phrase comping covers every family: Soulful, Gospel, Neo Soul, Chill and Deep close their verse phrases on the rhythm of the first bar too, never thickening the verse (no more attacks or notes than it replaces, at the bar's own dynamic).
- Build-up archetypes outside Afro and Latin too: besides the chord ladder, the riff preview (held chords, then the drop's own keys figure growing) and the drop-out (whole chords climbing, then two bars of roll and pickup only). Chosen per song and section; Jackin' keeps its ladder.
- Transitions with a harmonic gesture: in the stab and chopped styles the keys strike the next section's first chord on the last 8th of the section they leave, when the chord changes and nothing stops before it. Collision check: no tom fill plays under a snare roll.

## 0.85.0

- The hook's signature survives the whole arrangement: each family's pool figure is the melody (no per-song shape or rhythm overwrite), the head is anchored to the chord under its first note and keeps its intervals (only an avoid note on a strong beat steps aside), a later, higher chorus moves the whole head by an octave instead of folding it under the ceiling, and the call that opens every eight-bar drop phrase keeps its notes and onsets after the later passes. Head recall across drop phrases: 0.85 → 0.88 on average, 1.00 in six genres.
- Hook returns take the first drop phrase that states the hook whole (a lead that enters late no longer returns a truncated head), and keep the hook's own passing tones over the chord they were written on.
- The lead is phrased: each phrase rises in velocity to its highest note and releases after it, with bar-level accents (downbeat, beat three, light offbeat sixteenths, pushed syncopations); sung lines are tied (each note ends where the next begins), chopped ones are clipped short, and a sung line's long notes scoop into pitch and open into a gentle vibrato on the pitch-bend lane (a locked lane is kept). A saved project with expression curves uses file format 6.
- Target notes first: on a chord change the lead takes a tone the two chords share, then the one moving against the bass, then the nearest; some long targets arrive an eighth early (anticipation), never in the call that opens a drop phrase or in a singer's song.
- Drop dramaturgy: the bar before the song's peak keeps only its notes on the beat, so the peak arrives out of air; one song in two lets a later drop land without the lead, which enters on beat three.
- The verses rotate the hook material: head, tail, the head's rhythm on one tone, the head inverted.
- Tessitura, not a ceiling: a verse's median sits under the chorus (five semitones below in the first verse, one in the last, so the verses climb) and its two-bar phrases that would pass the chorus top move down the scale as a whole (the contour stays, strong notes settle on the chord); no more automatic octave drop or notes piled onto one top note.
- Energy: the strings join the verse thinning, the lead thins with the plan's density in the verses it solos, and the drop/verse density ratio is a tested target.
- GENERATE was profiled (2–95 ms per song, Release) and now has a cost budget test.
- Techno and Electro get a real hook: the first drop's opening bar becomes the riff that opens every eight-bar phrase of every drop (on the same key), the rest stays the engine's answer. Head recall in these genres: 0.52 → 1.00.
- Pedals: a common tone struck again on a chord change is held over instead. The drop's inner call varies its length by phrase (one, two or three notes of the head, after the first phrase).
- Whole-phrase comping: in the stab and chopped styles the keys close each verse phrase (its span from the genre grammar) with the rhythm of its first bar on the closing chord; the verses breathe in two-bar pairs (the band's answering bar a touch softer, applied last so every scope agrees); the interlock ceiling is declared (two parts per offbeat, three in Afro and Latin, never fewer than two).
- Same notes on every platform: the core is built without fused multiply-add (Apple Silicon rounded one lead note differently).
- New test: every drop phrase opens with the song's hook signature.

## 0.84.0

- The hook is the song's material: each family (sung, chopped, pulse, stab) draws from its own pool of figures, the first verse phrase opens with the chorus head in the verse register, and motif development now works on the written hook instead of being overwritten by it.
- The lead knows its role in the verses: while another part solos it lets some ornaments go (fewer as the song climbs), and it stays under the chorus: a verse that sits higher than the chorus on average sings an octave lower, and no verse note passes the first chorus's top, so the drop is the song's height ('90s Piano verse-to-drop register: −1.1 → +5.1 semitones). Out of its range the line turns back by step instead of jumping an octave.
- No bar of the hook collapses onto one repeated note, and an eight-bar phrase that came out identical to the previous one develops its answer (also on internal hook returns).
- Genre grammar applied beyond direction: Piano House (four-bar lines, open voicings) and '90s Piano (short riffs, clipped stabs, fewer suspensions) are now told apart; the final octave lift follows the song plan, so Deep, Chill and Techno keep their register; one keys-answer mechanism per style instead of two; a genre change drops the old style's automatic section chords.
- Interlock: the rhythm section counts (an offbeat the bass, the kick or, in Afro and Latin, the congas already play leaves the melodic parts less room), the most crowded offbeats are cleared first, the budget is counted in attacks and no two-bar window gives up more than a third of a part's attacks (offbeat collisions 1.5% → 1.3%). The guitar leaves the piano's attacks as the piano will finally play them.
- Energy curve without the cliff: a verse thins up to a quarter of its ornaments (the surest first) instead of all or nothing, breathes in two-bar pairs, also shapes four-bar sections, and in Afro and Latin thins the small percussion while the congas and the montuno stay whole.
- APPLY after reordering or resizing sections reshapes the parts for the new form instead of restoring the take shaped for the old one.
- New tests: suspension frequency by genre, Piano House vs '90s told apart, APPLY after a section reorder.

## 0.83.0

- A plan for the whole song instead of a hash per section: every section knows its role (which verse, which drop, what comes next) and gets its phrase length, its soloist, its cadence and its tension, density and gate from it. Inserting or moving a section no longer reshuffles the others' choices; the last verse before the final drop stretches its phrases and hands the comp to the other voice.
- The energy curve plays, it doesn't only push velocity: a verse that is not the peak leaves out some single off-grid ornaments of keys, guitar and hand percussion (never a beat, an accent, a stab or a percussion anticipation of the hat), short notes take the section's gate (tighter in early verses, longer in the break). Decided by position and pitch only: NEW FEEL never changes which notes stay.
- The motif is an object that transforms: in phrases of 2, 3, 4 or 6 bars the lead develops it by fragmentation, inversion and augmentation (A B A' B'), not only by repetition.
- Phrase endings follow the plan: a half cadence before a drop, a suspended 4th that resolves to the third before a break, a full close at the end of the song.
- Counterpoint against the harmony: at a chord change the lead lands on a chord tone (a passing note moves by step), prepared 4-3 and 9-8 suspensions resolve, and long thirds and roots sometimes take an appoggiatura, more often as the section's tension rises (about two resolved suspensions per song, was 1.3).
- One hook per song, really: the hook is seeded from the first drop and a regenerated drop clip keeps it (the same head after a clip regeneration in 82% of songs, was 64%); when the hook's response has fewer accents than notes it keeps the contour's turning points. In Soulful, Gospel, Jackin, Piano Jack, UK Garage, Disco, Dance Stabs and Latin the keys answer the hook head an octave down, above their voicing, at the end of an eight-bar drop phrase where the lead rests.
- Interlock: on each offbeat sixteenth of verses, drops and breaks no more than two melodic parts attack together unless the whole band hits with the kick; the soloist keeps its notes, the others give way (offbeats with three or more parts fell from 3.4% to 1.2%, Piano Jack from 9.3% to 0.9%). The comp leaves at most two chords per two bars to the melody.
- Buildups by archetype: in Afro and Latin House the tumbao and the montuno carry the lift with a growing velocity and the top voice doubled an octave up in the last quarter, instead of being cleared (bass in the buildup at 85% of the verse, was 44%). The bass enters a section with a scale step pickup when the bar before is silent; percussion pickups never land on another hit.
- A grammar per genre: one row per style says how it composes — hook family, verse phrase lengths, the comping voice, tension, density and gate from the first to the last verse, how readily the lead leans on suspensions (Soulful and Gospel about four or five per song, Piano Jack and Dance Stabs under one), how many parts interlock on an offbeat (three in Afro House), whether the keys answer the hook, how far the line climbs and whether the last drop jumps an octave. The plan and the band passes read it instead of constants spread through them.
- The register arc: the climax of each later verse and drop climbs above the first (about two to three semitones on average, up to a fifth by style), its neighbours stepping in so no leap wider than a sixth opens. Deep House, Chill and Techno keep the last drop in the hook's register instead of jumping an octave.
- VOCALS PRESENT planned beforehand: the verses of a song with a singer are phrased in fours, the plan follows the voice, and in each bar the singer leaves the lead writes a whole answer, the head of its phrase fitted into the window and closing on a chord tone, instead of a line cut afterwards (orphan single notes in the answer windows fell from 20-85 per genre to almost none; 99% of answers close on the chord).
- NEW FEEL steadier: the lead's phrase grid, its target notes at chord changes and its clearing of the piano read the written grid, not the played timing; regenerating the lead alone keeps every bar's harmony (lead NEW FEEL changes fell from 3 to 2 in 96 test songs).
- Fixes: a genre's harmonic rhythm no longer leaks into the next genre (Deep's two-bar chords into Piano House); a chord list no longer counts the same chord twice; changing HUMANIZE alone reshapes the band's take instead of handing back the old one; the piano clears a bass note by its first half beat, so regenerating only the keys keeps every bar's harmony.
- Tests over many songs instead of one seed's notes: hook recall, flat bars, interior accents, eight-bar development, interlock, Afro/Latin buildup bass, hook after clip regeneration, HUMANIZE round trip, harmonic rhythm across genres.

## 0.82.0

- One ensemble clock: every part now reads the same slow wander at the same beat of the song, coupled by role — the kick barely moves, hats and percussion breathe most, bass and lead stay close to the pulse — instead of each track drifting on its own. Each attack also takes a small played variation of velocity and gate, a chord sharing one gesture; a ghost never becomes a backbeat, and barline entries never anticipate their section.
- The drummer's feel reaches every percussion lane: rim, ride, tambourine, conga, cowbell and toms borrow the same real drummer's placement and accents as the hats and snare, each at its own strength. Two drummer windows morph slowly into each other across a section, and steps a drummer left empty interpolate their neighbours instead of snapping back to the grid, so a long section no longer loops one two-bar micro-timing exactly.
- Played passages are re-played, not looped: every repeat of an eight-bar drummer passage takes a shared timing breath, its own velocities and its own gates, so the second and third time through a drop feel played again rather than copied.
- The played keys and bass phrases swing with the band: their 16ths after the beat now sit as late as the hats' (they were written straight under a swung kit).
- The bass makes room for the kick: where the kick plays four to the floor, a bass note struck off the beat stops a 16th before the next kick instead of ringing through it (Deep, Chill and Neo Soul keep their legato sub; a chord change anticipated on the last beat stays tied).
- The comp leaves room for the melody: off the beat, a keys chord that would land with a sung lead note is left out, so the lead speaks and the keys answer in its gaps (at most a quarter of a section's chords; the piano riff genres keep their riff).
- A climax per song: about one song in three reaches its last drop by subtraction, four bars of drums, bass and the hook alone before the band comes in; the others by addition, as before.
- The hook is teased: the break before every drop after the first ends with the hook's first gesture, softer, two bars before the drop, then silence.
- The Soulful verse dialogue between keys and bass survives a NEW TAKE of either player alone (the keys took another plan and both could lead the same bar).
- JUCE 8.0.18-security, the security fixes of the JUCE 8 line: protection against malformed audio and image files, invalid data from hosted VST3 plug-ins, ZIP entries through symbolic links, deeply nested JSON, XML and project data, and overflows with very large strings and buffers. The plug-in scanner keeps its WaveShell and host-context fixes.
- The same song on Windows, macOS and Linux: the drums, guitar and lead engines drew a fill note's step and bar in an order C++ leaves open, so the Windows build wrote other snare ghosts and licks (and the strings, keys and guitar that answer them). A test now compares the notes of each platform with Linux.

## 0.81.0

- One hook per song: the first drop's opening two bars of lead come back at the head of every drop and every sixteen bars, moved onto the chords they meet; in the last of two or more drops the whole chorus sits an octave higher when the register allows. Between drops the hook's opening now matches 75–100% in most styles (was 10–40%).
- An energy curve over the whole song: intros, breaks and outros play softer, each returning verse a little harder, each later drop harder again, the last the peak. The second drop is stronger than the first in 86% of songs (was 72%), the peak falls on a late drop in 94% (was 85%).
- The same MIDI on macOS, Windows and Linux: a random piano riff draws its beats in a fixed order (macOS builds played other riffs from the same seed), and notes with the same attack keep their order.
- Parts that develop instead of looping: the lead's phrases, answers and cadences grow across long drops and returning sections (recalled hook openings, turns at the top of the register, answers fitted around the piano and guitar), the keys' comping develops across phrases and connects repeated chords to the next voicing, and returning guitar phrases shape themselves around the comping. In Techno and Electro, bass and stabs trade phrases with the kick across drops.
- Style details: Afro piano inner voices lock with the congas, Latin octave replies with the tumbao; Disco bass replies and piano syncopation follow the kick; Soulful, Gospel and Neo Soul bass recalls follow the keys; Deep House shaker replies and turning lead pedals; closed hats phrased around open-hat accents in Garage, Neo Soul and Gospel; the shuffled lead keeps its swing in UK Garage and Neo Soul.
- Forms: automatic breaks built from the harmony that follows, chorus openings recalled; short transitions and outros respected in Gospel, Neo Soul and Chill; counter-melodies only inside the singer's real rests.
- A clean band: two parts never hold a semitone against each other for half a beat or more. The lead keeps its note, then keys, guitar and strings; the other part stops where it enters or lets that one chord note go. Sustained rubs fell from up to 14% of bars (Neo Soul) to about 1% or less in every genre.
- A more singable lead again: a third out and back becomes a step, also after the later passes (steps up to about half of the lead's moves in Gospel, Deep, Neo Soul and Chill).
- NEW TAKE always gives a different take; MIDI stays stable across vocal phrase changes, octave folds and repeated Apply.

## 0.80.0

- Played phrases instead of step grids in Soulful, Gospel, Deep, Disco, Neo Soul and Chill. Verses and drops of eight bars or more play eight-bar passages of real drummers (snare, rim, hi-hats and toms from the Groove MIDI Dataset, under the song's swing); the kick, cymbals and the section's last bar with its fill stay the engine's.
- The bass plays four-bar phrases written as a player plays them (root, fifth, octave, approach notes into the next chord, dead notes) and the keys comp with written phrases on the engine's own voicing. Each take picks its phrase, its start and small details; a repeated section plays fuller.
- NEW FEEL changes only timing and dynamics, never the notes, including the lead: its melody now avoids semitones against the chords, so the same take always comes out the same.

## 0.79.0

- The drop opens fuller than the Lift. A drop with no closed hat (an off-beat open hat alone, as in Piano House, Afro and Latin) gets soft 16ths under it (8ths in Afro and Latin), and the Lift's hats follow the drop's: they no longer fell from 16ths to four hits a bar on the drop.
- The Lift's guitar never plays busier than the drop's, and the drop's first phrase keeps the guitar (a part rests only from the second phrase).
- Percussion the drop has and the Lift lacked enters in the Lift's second quarter with the drop's own pattern, rising (Piano House's Lift had none).
- A more singable lead: on the weak 8ths and 16ths of a phrase, a repeated note becomes the scale's neighbour on the way to the next note, and a leap of a fourth or more becomes a step; the notes on the beat stay. Steps went from 35% to 48% of the lead's moves, repeated notes from 27% to 17%, leaps from 12% to 9%. Not Techno or Electro.

## 0.78.0

- Fills phrase the section instead of landing on every eighth bar the same way. The section's last bar always fills; a phrase end takes a whole fill, its last two beats or a one-beat pickup; after the first phrase, a half phrase now and then gets a pickup or a short fill. Drawn per song, section and bar, the same for every drum part; the crash comes with the fill.
- Section changes overlap, as a band plays them. On a barline that is not a drop, about two parts in three that come in wait a bar (now and then two), and about two in three of the bass, drums and percussion that drop out leave two beats or a bar early: 4.2 parts change on the same beat instead of 5.7. A drop still lands with everyone.

## 0.77.0

- Each chord has its own colour. The tonic keeps the song's extension; the V takes a 13 (a sus in the add9 styles), the ii an 11, the IV a 6/9 in a ninth song, the iii and the vi plain sevenths: Ebmaj9 – Cm7 – Fm11 – Bb13 instead of four add9 chords. Piano, guitar and lead share the colour.
- Slash chords walk the bass: a chord whose third leads by step into the next root plays its third in the bass (Cm – Fm/Ab – Bb/D – Eb). Most songs; not the electronic genres, Latin, Afro or a bass line written by hand.
- Bass lines are four-bar phrases: the line, its first bar again, then a turnaround bar of the genre's idiom (a walk up the chord, an octave run, a held root and a push) into the next phrase, instead of one two-bar figure looped.
- The keys groove plays as four bars: the groove, then a variation of it as the answer.
- A drummer's feel: each section's hats, shaker, snare and clap take the timing and accents of a real drummer's two bars (soul, funk, hip-hop, dance, afrobeat or latin, from the Groove MIDI Dataset by Google Magenta, CC BY 4.0); the kick stays on the grid. Soul, Gospel, Disco and Neo Soul also take up to three of the drummer's ghost snares every two bars. Not the electronic genres or Jackin'.

## 0.76.0

- The Lift builds in every genre. Piano House, Piano Jack, Garage, '90s, Dance Stabs, Jackin', Techno and Electro started their lift fuller than the drop; now every lift starts at the break's level and rises bar by bar into the drop. Jackin' keeps its drum jack while the band builds.
- No two bars of a lift are the same: the keys climb in register, turn their inversion every bar and move from halves to quarters, a 3-3-2 push and 8ths, and they never play busier than the drop they lead into.
- The bass holds a pedal on the dominant under the lift, re-struck faster bar by bar (two-bar notes, halves, quarters, 8ths jumping the octave); in most lifts it leaves the last bar to the snare roll.
- The stop before the drop is a breath of one or two beats (it was up to two bars of silence), and the lead's three-note pickup plays inside it, straight into the drop.
- The band respects that stop: a held guitar chord or a longer piano note no longer rings into it.
- The piano of Soulful, Gospel, Deep and Neo Soul plays with the sustain pedal, lifted on each chord change; Soulful, Gospel, Deep and Chill get a longer touch and a more legato bass.

## 0.75.0

- The bass sings over two bars: in the second bar of each four, its repeated roots after beat two climb through the fifth, the octave and the tenth into the next bar, instead of the same root-fifth-octave cell in every bar.
- The guitar either plays its figure or holds. Under a phrase the lead plays, the second half of each bar becomes one ringing chord; where the lead rests, the guitar keeps its 16ths. Not in Jackin', Disco or with a solo guitar, where the guitar is the groove.
- A drop's closed hat runs soft 16ths on the clip's swing where the engine left them out (98% of drop bars now have them; not Afro, Latin or Jackin'). The keys drop a soft ghost of their chord on the last 16th of a beat, at most twice a bar. With the bass ghosts, soft notes in keys and bass went from 1% to 3.9%.
- A new guitar take is compared with the previous one on the first half of each bar, the part that keeps its figure.

## 0.74.0

- The Lift is a build-up. In the genres whose lift played like a verse (Soulful, Deep, Gospel, Afro, Disco, Neo Soul, Chill, Latin) it started fuller than the drop and then thinned, so the drop did not arrive. Now it starts at the break's level and adds a part every quarter of its length: closed hats, a half-time kick and a held bass pedal; then the percussion; then the clap, the four-on-the-floor kick and 16th hats; then an accelerating snare roll and the bass in 8ths. The keys play chords, quarters then 8ths, that climb in register and velocity. The lead rests until a three-note pickup into the drop, and the open hats wait for the drop. Measured over 170 lifts: 54 notes a bar at the start, 65 at the end, 68 in the drop (it was 85, 54 and 69). PRE-DROP SILENCE and SNARE ROLL still apply.
- The lift's chords are a pedal toward the dominant (IV, then V; bVII in Afro and Dorian), not a third progression different from both the break and the drop.
- The hook moves on the scale, not on the chord: a note on a beat or a long note lands on a chord tone, a short one in between is a passing tone or an appoggiatura. Its eight bars run A, A (first bar, then the band answers), B (a third higher), A' with the lifted tail, and the first phrase starts on a two-note pickup. Steps of a tone or less in the drop's lead went from 33% to 53%.
- One plan for the band: in each four-bar phrase of a verse or drop at most three melodic parts play. When keys, strings, guitar and lead would all play, the guitar rests one phrase and the strings the next, in every genre. The pad stays between C3 and G4 in three voices (root, third, seventh or fifth) that move to the nearest note of the next chord, and the rhythm guitar stays under C5. Notes sounding at once in a drop from G3 up: 3.3 → 2.5.
- Dynamics inside the bar: the kick leans on one and three, the closed hat accents its offbeats and lightens the 16ths in between, and the bass plays a muted ghost before beat three every other bar.
- The lead's semitone check against the band is decided per half bar, so NEW FEEL never changes its notes.

## 0.73.0

- The song has a hook: a two-bar lead figure (syncopated, with a long note and a peak) chosen per song from 48 shapes, stated in every drop and answered by a tail at the end of each eight-bar phrase.
- Chord changes are pushed over the barline: at about a third to half of the changes in verses and drops (more in UK Garage, fewer in Deep, Chill and Neo Soul) the keys and the bass play the next chord an 8th early and hold it into the bar, the kick staying on the one. Guitar parts read a pushed chord where it belongs, so NEW FEEL keeps each bar's harmony.
- A new guitar take is compared with the previous one over the same bars and by pitch class: a part that enters late, or a strum played up instead of down, made a repeat look new.
- Section B: in verses and drops of 16 bars or more, the second eight bars of every sixteen answer the first. The keys change inversion, the bass adds a soft push on the "and" of two, and an open hat that plays fills the offbeats. Song genres (Gospel, Neo Soul, Chill) have 16-bar verses most of the time.
- A pocket, not scatter: each part sits at its own distance from the kick, with only a small wander around it. Snare and clap lay back about 11 ms in Deep, Garage, Neo Soul, Soulful and Chill. Keys, guitar and strings sit a few ms behind, and the bass and lead sit on the beat (the lead dragged about 16 ms).
- Dynamics breathe: the phrase arc moves about ±10% over eight bars (it was 2.5%), snare and clap follow it too, and the last two bars of a section build into the next. The lead's velocities can move up to 15 from their neighbours (it was 6).
- VOCALS PRESENT makes room for the voice. In a verse's sung bars, and through a whole chorus, the keys, guitar and strings move the notes in the singer's register (from F4 in a verse, from C5 in a chorus) an octave down into the chord. In a verse the lead answers only in the second half of the free bars. Comping in the voice's range drops by 40-60%, and the lead in verses by about 75%.
- Verses build in and choruses climb. In the genres that breathe, the strings pad and shaker join on bar 5 of a verse and the open hat on bar 9. About half the verses that lead straight into a drop take the kick and bass out for their last bar, and the bass walks in on beats 3 and 4. A later chorus sings the hook higher, and the last chorus opens its hats all the way through.
- More grooves across songs: the string pad picks a rhythm per song (held, restruck on the half bar, 3-3-2 stabs, offbeat pulses, or two-bar chords). Techno and Electro drums also draw from the curated grooves, and the Latin bass has eight tumbao figures instead of four.
- With VOCALS PRESENT a verse's lead may rest entirely: a take left with one note no longer kept all its notes under the singer.

## 0.72.0

- Verses and drops last 32 bars at most (48-bar loops made a Jackin' song ten minutes long and repetitive).
- The bass plays phrases, not loops: every fourth bar a way out into the next chord (a fifth, the octave, a chromatic step), every eighth a longer fill, in one of three idioms chosen per song (fifth-octave-approach, octave pumps, a syncopated push); in the second half of each verse phrase some upbeats jump the octave. One bass bar repeated up to 90 times in a song.
- The keys answer in the second half of each eight-bar phrase: every other bar pushes the next chord a 16th early.

## 0.71.0

- A Lift lowers the energy, never the level: the build-up (and the last eight bars of a verse into a drop) no longer fades in like a fader. The keys keep full expression (CC11 ramped from 60), the percussion and the volume lane keep their level (they rose from 0.82 and 0.72-0.86), and the Piano, Guitar, Lead and Drums engines play the build-up at the section's level with at most a slight crescendo (they started at 0.65-0.9). The energy drops with the parts that leave: bass and kick in the last bars, the riser, the stop before the drop. A new `--lift-audit` renders songs with a Lift and checks their short-term loudness (LUFS-S) entering it.
- VOCALS PRESENT is heard: in a sung bar of a verse the keys and the rhythm guitar leave the 16ths between the beats and the 8ths to the voice, and the keys play softer (the comping went on in full under the singer).
- The bass chooses from five to seven idiomatic lines per genre (three or four before), and in a drop every other short upbeat note jumps the octave.

## 0.70.0

- Songs of a genre are no longer one song: about half the time the keys, the guitar and the drums play one of the plugins' own curated grooves of the genre (the Piano alone has 200+) instead of the random generator, and a regeneration never takes the groove it had (it must also sound like another figure).
- The keys take a character per song from the genre's idioms: short stabs, a mid comp, chords held long, a high sparkle, low warm chords or an octave riff (they kept one length and one register in every song).
- The random keys write from sixteen one-bar figures per genre (eight before), with rests, pick-ups and answers.
- The chorus opens up: in a drop the keys double the top of their on-beat chords an octave higher.
- A guitar note doubled an octave never lands on a strum note of the same pitch; with VOCALS PRESENT nothing of keys, strings and guitar stays above C6 in verses and choruses.
- A variety test: ten new songs of every genre must change the keys' figure, use more than one character and include curated grooves.

## 0.69.0

- The kick's rest in the middle of a long drop or main is no longer a rule: about half of them in Piano House, Soulful, Gospel, Disco and '90s, one in seven in Jackin', Garage, Afro, Techno and Electro, never in the song's first main or drop (every 32-bar drop had it, always in the same place).
- Changing the chords changes the whole song: the chorus, the breaks and the lifts (First break, Soulful chorus, Lift, Closing return...) answer the new main progression. They kept their old chords, in every genre. Sections whose chords you set by hand, or fitted to a vocal or an audio take, keep theirs.
- Accessibility: buttons and knobs have names for screen readers (their tooltip or caption), from the shared module.

## 0.68.0

- The pocket keeps the swing: 8ths, upbeat 16ths and triplets each have their own placement (one pocket for 16ths and triplets pulled swung upbeats back to the grid, 3-5 ms flatter in every genre), and Afro keys keep their rolled chords' timing (their top notes were pulled straight, 0 ms against the band's 11.5).
- Windows: a new window that gets the handle of one just closed has a dark title bar too.
- The nightly native-host test no longer fails when saved plugins reload faster than it samples.

## 0.67.0

- Keys double strikes are gone for good: the piano motif groups an arpeggiated chord by 16th (on the 1/32 grid a chord split across a 32nd still struck twice, 1-2% of the notes).
- Windows: the dark title bar is applied once per window (it was set on every window 20 times a second).
- SYNC is translated in the sample browser.

## 0.66.0

- The guitar has its own register in Piano House and '90s: its high shapes (stab, chank, scratch, slide, arpeggio) play an octave under the Piano House keys and above the '90s octave triads (unisons with the piano fall from 24% to about 15% and from 45% to about 27%).
- Keys no longer strike some notes twice 29 ms apart: the piano motif grouped an arpeggiated chord as two attacks and copied the whole chord for each (7% of the notes in Afro, 3-4% in '90s, Latin and Piano House; it was also the keys' extra swing in Afro).
- Electro drops differ in keys, guitar and drums too, not only bass and lead.

## 0.65.0

- Afro House keys, bass, guitar and lead drift behind the grid by a hair only (keys sat about 7 ms behind the percussion).
- Guitar notes doubling the piano in unison move an octave, one by one, the chord keeping its size (Piano House and '90s still doubled up to 44%).
- Electro drops differ from each other: each draws its own bass figure (four rolling, offbeat and gallop figures) and percussion pattern.
- The Latin guitar montuno plays on the band's swing (it was straight).
- Engines: Guitar (no Afro chord on the one from the added chord part), Drums (accented plain Afro shaker and conga lines), Piano (Afro Phrygian label).

## 0.64.0

- One swing grid: keys, bass, guitar and lead take the drums' swing (in Afro House they swung 23-25 ms against the percussion's 12 ms); the family's one swing table (Afro 0.30); Electro and Techno swing on the same scale as every genre (the same knob swung three times as much).
- The lead swings its own upbeats (it copied the nearest onset's timing and played almost straight).
- Build-ups rise up to the drop's level, never past it (1.13-1.15 made the drop sound like a dip).
- "Theme preview" is a short main, not an 8-bar drop right after the intro.
- Gospel, Neo Soul and Chill are songs: 8- or 16-bar intros and outros with keys and bass from the first bar, verses of at most 32 bars, no DJ break before the verse.
- A guitar chord mostly doubling the piano in unison moves an octave.
- Pre-drop conga risers swing and move across the three congas.
- Scales: Neo Soul draws Dorian and minor progressions too, Disco Dorian funk, Latin a harmonic-minor progression; Afro the new Afro & Latin vamps.
- Electro drops roll their own bass figure.
- Engines: Drums (accented Afro shaker and congas, crashes after fills only in mains and drops, Afro toms from bar one), Piano (top voice without leaps of a fifth, Latin Harmonic), Guitar (no Afro chord on the one).
- Afro House: intros and outros are 32 bars of drums and percussion only (they came out 16 bars, with bass and keys in them); the bass picks lines that leave the four kicks to the kick drum (Afro Syncopation, Afro Tresillo) instead of the Deep Sub Hold; the drums no longer flam hats against the shaker, swing lighter, play the modern rim figure, never put the clap on 1 and 3 and tune their toms.
- Gospel intros are 16 bars (they often came out 32).
- Engines: Piano (flat borrowed chord names, harmonic major's iv as m6, Afro & Latin progressions, Clave Stabs on the clave), Drums (Latin Timbales clave, distinct presets, Afro Conga Run, Afro Poly 3:4), Guitar (Afro Pluck, Afro Palm 16ths, Afro Answer Lick).

## 0.63.0

- ARRANGE FROM VOCAL also rewrites `Sub bass` and `Counter melody` on the new chords (since 0.62.1 they kept the previous chords and could sound out of key).

## 0.62.1

- Vocal & reference arrangement: `Song form from reference` now preserves the reference audio's detected form, key, scale and tempo instead of overwriting them on generation; fixed YIN pitch-tracker CMND normalization for high vocal notes and local-minimum descent while speeding up analysis 5×–10×; `ARRANGE FROM VOCAL` now shares one drum-kit seed across all drum lanes, updates Sampler-based MIDI tracks and added `Vocal chops`, and removes redundant regeneration passes; `Melody to MIDI` no longer pushes an empty Undo step at the track limit.
- DSP, mixer buses & native effects: fixed `Native Compressor` Limiter-mode bypass (passes signals above 0 dBFS unprocessed while keeping latency aligned, with per-channel L/R meters) and eliminated cumulative floating-point drift in `LimiterDSP`; `Native Reverb` now honours `Dry / Wet` across arbitrary host block sizes; `listMissingResources` and portable project packaging no longer report native effects (`fga:*`) as missing or external plugins and now cover Return A / B chains; group sidechain sources now support added tracks (`18..31`) and remap cleanly on track deletion; `Master Tempo` automation now updates legacy Return B Tempo Delay and offline export tail lengths.
- MIDI export, Studio & UI: SMF export captures exact off-grid `Master Tempo` breakpoints, guards delta-tick underflow, and writes GM program hints for `Sub bass` (GM 38) and `Counter melody` (GM 81); Studio waveform note labels recognize `m7`, `dim`, `sus2` and `sus4` with zero heap allocations on repaint; added `Add audio track...` to the track context menu and localized `Native Return Effects` labels.
- Performance & code quality: fast non-ramping register path for `ChannelStrip` EQ, `O(1)` circular monotonic deque in `LimiterDSP`, silence/unity fast paths in `CompressorDSP` and `MixerBuses`, selective `detectorSignals` scanning in `AudioEngine::render`, precomputed Hann window in `SampleNoteAnalysis`, `O(N)` prefix-sum trend removal in `AudioAnalysis`, static regex in `LoopTempo`, single `length()` pass in `Project::normalise`, and MSVC shadowing warning cleanup.

## 0.62.0

- The add-track button is **+ TRACK**: MIDI track, **audio track** (choose a file; it starts at bar 1, ready for ARRANGE FROM VOCAL), sub bass, counter melody, vocal chops.
- ARRANGE FROM VOCAL gives a new take on every run: chords drawn among those that hold the melody almost as well as the best, and new parts for every unlocked band track. REGENERATE on the vocal track does the same (it changed almost nothing).
- After a genre change, sections still named by another genre take the new genre's names (a song arranged from a vocal kept "Jackin drop", "Quick break"...).

## 0.61.0

- Build-ups with half-bar chords play each chord for a bar: the progression fills the eight bars and turns only in the last one (it cycled every four bars and turned twice).
- The rename dialogs for tracks and sections have an English title in the English interface (it was Italian).

## 0.60.2

- Mix Assistant & project saving: added `Sub bass` tracks receive bass-appropriate 25 Hz high-pass filtering, dry sends, bass compression and Group A kick-sidechain routing (instead of generic 90 Hz cuts and reverb/delay sends), with dedicated profiles for `Counter melody` and `Vocal chops`; bypassed Master EQ bands are now preserved on project save (`masterEqBypassed`).
- Harmony, MIDI editor & tools: global harmony edits update all unlocked harmonic, `Vocal chops`, `Sub bass` and `Counter melody` tracks even when a manual MIDI or audio track is selected; Guitar lane drawing in the Piano Roll and Electronic harmonic trimming follow `harmonyOrigin`; `CIRCLE OF FIFTHS`, `VARIANTS`, `A/B` and `MIDI LEARN` honour independent Section Harmony, and `DEVELOP` clears stale loop sources on the target clip.
- AI Composer, Studio & UI: `NEW SONG` resets `tempoAutomation`, `SECTION EDIT` passes the section's resolved harmony, and `Sub bass` / `Counter melody` / `Vocal chops` receive dedicated roles, ranges and monophonic cleanup; left-edge clip trimming preserves manual Piano Roll edits on looped clips; reversed MIDI notes follow the tempo curve; `Sub bass` and `Counter melody` expose their pump, sidechain, density, chorus and regenerate controls in the Instrument Panel; mixer `AUTO`/`TRIM` badges restore their `9.5 pt` bold font, and `FREEZE` disables with an explanatory tooltip while Master Tempo is active.

## 0.60.1

- Master tempo: points move, resize and delete with sections; target duration and the timeline target marker measure through the tempo curve; VST3 plugins receive continuous playhead seconds/samples; track freeze is blocked (and unfrozen) while a tempo curve is active; the lane header displays BPM instead of percentages, random lane automation stays disabled on Tempo, and the LCD lights `TEMPO` when the lane is active.
- Harmony and bass: half-bar (`chordSteps == 8`) build-up progressions fill the full section instead of collapsing to zero chords; clicking half-bar or offset section chords on the ruler opens the exact chord slot and the active chord pill updates on playback crossings; bass approach notes stay at or above `E1` without jumping up an octave; added Vocal Chops tracks follow key, scale and chord changes; `fitToVocal` and audio-reference chord detection weight the diatonic 7th when chord extensions are enabled.
- Arrangement & UI: `SUB BASS` and `COUNTER MELODY` are available in the track context menu; `SWING` shows an accent indicator when a groove template is active; `vocalToMidi` normalises note velocity by per-note mean RMS against the vocal peak; section energy and regenerate commands record a single Undo step, Undo RAM accounting covers expression and automation lanes, and duplicate regeneration passes in vocal/audio arrangement are removed.

## 0.60.0

- The target duration works out the tempo from the sections it really resized (a section a free clip holds keeps its length).
- Shared engines: no hung note before beat 0, the strings' rising pad is not struck twice, 11th and 13th chords only take consonant colours, harmonic major spells its flats.

## 0.59.1

- The bass's lock to the kick follows the mutes after loading a project, a new song or an undo too.
- The target duration counts free clips past the last section.
- More composed messages are translated: a sample loaded, a missing sample while a project opens, the Mastering Assistant's errors.

## 0.59.0

- Piano, bass, strings and guitar count the chord cycle from each section's start, like the lead, the sub and the ruler: a section that does not start on the cycle (6 bars after 8, three chords in eight bars) no longer plays other chords than the rest of the band.
- Import MIDI no longer reads past its tables on diminished, half-diminished, augmented or sus chords (a Bm7b5 was read as B major); those chords come in as the major, minor or dominant they stand for.
- Build-ups: the progression fills the eight bars and turns only in the last one (a short vamp hit the dominant every two or three bars); Afro and Dorian turn on a major bVII instead of a V7.
- The bass locks to the kick also after a bass or kick edit, at the tempo where the kick plays, and never to a muted kick.
- VARY FORM and the target duration move free MIDI and audio clips and the automation with the sections, never cut a free clip, and measure the song through the MASTER TEMPO lane.
- Guide chorus and reverb play when automation raises them from zero.
- Strings and guitar never move under the bass register at a section change.
- Shared engines (Fase Groove Drums, Guitar, Piano): edited grooves keep their genre; Afro/Latin tumba on the Low Conga, congas and clave from the intro, kick pushes kept; guitar ROOT lane on the root, four-string arpeggio, walks into the next chord; gospel thirds fill walks down; Lydian Jack bVII major; lighter guide drum synthesis.
- 164 error messages and 26 menu items and labels are translated in every language (some Italian texts showed in the English interface).
- Release notes match the exact version; a push no longer cancels a release build under way.
- Latin House guitar montuno: full chord on each beat, broken (top note with the voice under it, or with its octave) in between, and the offbeat before a chord change anticipates the new chord.
- Techno gets the build-up filter opening also when the genre is chosen (as on SONG).
- Genre progressions and bass lines are looked up by name, so a preset added to a library never shifts them.
- Faster generation: the lead's phrase lookups and the held-note trims no longer scan the whole song for each note; the bass pump computes one exponential per block.
- Shared engines: Variation Lab maps diminished chords to their dominant; a random piano riff's halves differ; preset names match their chords; drums choose open over closed hat only when the open one plays; the guitar recognises C6 and Csus2 from their bass note.
- The bass's lock to the kick follows a mute of the bass or the kick at once.
- Guide reverb and chorus fade out when automation brings them to zero (their tail was cut).
- The target duration plans the form on the bar counts and resizes the sections once (it rebuilt the whole project up to 512 times).
- A push marked [release] is never cancelled by a later push.
- Ten messages made of a text and a value (sample limits, a missing sample, the export peak, the AI service's reply) are translated in every language.

## 0.58.1

- Lead melodies play their notes again: two thirds of them were cut to a 15 ms click wherever the original phrase had a short gap. The melody now holds each note until the next one or the end of its phrase; a note that would be left shorter than a 16th is left out, so the stop before a drop stays silent.

## 0.58.0

- Release Candidate: it gathers the 0.57.x work on harmony per section, natural song forms, the band's roles and voicing, the master tempo lane and arranging from a vocal.
- Guide drums: a closed and an open hi-hat never sound together; one played within 40 ms of the other is the same hit, and a later one chokes it, as on a real hi-hat.

## 0.57.33

- The bass locks to the kick when it is played and exported (audio and MIDI): an attack landing 0-25 ms after a kick plays with it, so kick and bass no longer flam in the low end (it happened in 30 of 32 test songs). The notes in the project stay as written.
- The bass never goes under E1 (the sub-bass part owns that range): lower notes move up an octave.
- A breakdown that runs into a main part or a drop with no build-up and no stop ends on a one-beat fill rising into it (16th snares; toms in Afro and Latin House).
- With the master tempo lane the ruler, clock and export time are computed segment by segment between the lane's points instead of in 1/64-beat steps from the song start (a long song with a tempo lane no longer slows the timeline down).

## 0.57.32

- Strings and guitar keep their register from section to section: a section whose centre would jump 9 semitones or more moves an octave toward the one before (pads no longer leap an octave at a section change; under the voice with VOCALS PRESENT).
- Low-interval limit: no third or second under C3 inside a piano, strings or guitar chord (the lower note goes up an octave, or out when doubled).

## 0.57.31

- Plugin states are saved (on edits and Undo) while no audio block is running when the transport is stopped; during playback they are read alongside the audio, as hosts do, so edits never drop the sound out.
- Undo, Redo and shortcuts wait until a project or an Undo has finished reloading its plugins (a second Undo could apply the wrong state).

## 0.57.30

- Afro and Latin House: in a 24-bar intro or outro the bass comes in with the strings (the strings came 8 bars early).

## 0.57.29

- Afro and Latin House: the strings come in with the bass in every intro and outro (in the 32-bar ones they came 8 bars early, a pad over drums alone).
- The drop's phrase, once started on the tonic, must still differ from the main part's (a rotated vi–ii–V–I became I–vi–ii–V, the verse again); when the genre has a single drop phrase, a later drop keeps it with another cadence.

## 0.57.28

- Harmony: every drop starts on the tonic (I or i), so the build-up's dominant resolves into it; a later drop takes another phrase of the genre, so the second chorus is not a copy of the first.
- Afro and Latin House: a short intro or outro (16 bars or less) keeps its first 8 bars rhythm only (the DJ's blend), then bass and strings come in together (no strings alone over the drums); keys, guitar and lead arrive with the main part.
- RANDOM CHORDS in Latin House keeps the song's mode (minor stays minor).
- Engine: the plugin delay compensation is recomputed only when the instruments, their inserts, their reported latencies or the mix change, not on every block, so its delays no longer flush mid-playback; the guide reverb is skipped at zero; master, volume and pan automation are read along the block instead of searched for every sample.

## 0.57.27

- Fixes from a review of 0.57.26:
  - the Sub Sine guide sound is kept (it turned into Warm Pad on save), and every guide-voice track lists all 8 sounds;
  - every part follows the same chord: chord cycles start at each section (as the parts play them), so bass, lead, sub, counter melody, chord names and the ruler no longer drift from the piano after a 4-bar build-up or with 8-chord progressions;
  - the light kick sidechain on the bass is applied again in the four-on-the-floor genres (it was reset);
  - a pentatonic lead uses the scale's own pentatonic (minor: 1 b3 4 5 b7);
  - the build-up's last bar is a major dominant in minor keys too (V, not v);
  - RANDOM CHORDS in Latin House draws Latin phrases, and a new Latin project starts on a four-chord Latin phrase;
  - a bass line's "7" on a triad plays the fifth, not an added flat seventh.

## 0.57.26

- Song form by genre: Afro House and Deep House go from the intro into the groove (no breakdown right after the intro); every drop gets a build-up before it (not in Neo Soul, Chill and the jackin styles; an intro still drops straight into the groove). Forms you write stay as written.
- Piano and guitar get two roles outside the drops: a busy guitar thins its strums on the piano's attacks and plays in the spaces, so the main parts are lighter and the two answer each other.

## 0.57.25

- Harmony develops through the song: the drop gets its own phrase of the genre (same key, another first chord), the breakdown two of its chords at half speed, the build-up turns on the dominant in its last bar (Deep, Afro, Chill keep the main loop in the drop; Techno and Electro one loop).
- One band, not separate parts: the bass on chord tones on the strong beats; strings and guitar never a minor second or ninth from the piano or the lead; piano, strings and guitar out of the bass register while the bass plays.
- The lead brings back its motif in every 8-bar phrase (A B A′ B′), moved to fit the chords.
- Piano, strings and lead play in a pocket (their own placement within about 6 ms, not random scatter); the lead's dynamics follow the phrase.
- In songs with drops the main parts are lighter (the band, not the drums), so the drop is the fuller section.

## 0.57.24

- GENERATE menu ▾, for the selected audio track: **VOCAL TO MIDI** (the sung melody on a new MIDI track), **GROOVE FROM AUDIO** (timing and accents of its attacks on the 16ths, no slicing needed), **CHORDS FROM AUDIO** (key and section chords from a loop or a song), **SONG FORM FROM REFERENCE** (key and form of a reference song in 8-bar blocks by energy; a new song is generated on it).

## 0.57.23

- Afro House drums: the clap (or a snare) can come from the first kick: on all four beats with a soft snare, on 1 and 3 with a rim on 2 and 4, or an accent on the one every other bar; a soft kick push into beat 3; the congas play three drums (tumba before beats 3 and 1, quinto on the soft offbeats) instead of one.
- New drum kit **Afro Organic** (deep round kick without the click, woody snare, clap with its room, soft airy hats), the default for Afro House.

## 0.57.22

- **Master tempo** lane (AUTOMATION → Master tempo): the song keeps a constant BPM unless you draw points; steps and ramps from 30 to 300 BPM. Playback, audio export and stems, the clock and ruler, the MIDI tempo map and the arrangement text file follow it; the arranger never writes it. Removing or bypassing the lane restores the constant BPM.

## 0.57.21

- **ARRANGE FROM VOCAL** (GENERATE menu ▾): select an audio track with an imported vocal; the arranger finds its notes (pitch tracking), key and sung bars, writes chords that hold the melody in each sung section, turns VOCALS PRESENT on following the real phrases and re-renders the band on the new chords (one undo step).
- VOCALS PRESENT, right-click: **Where the imported vocal sings**, saved with the project.

## 0.57.20

- Export for mixing in another DAW: **32 bit float** WAV (keeps the headroom), and a **Stems** choice in the encoding window: **Dry (no effects)** or **With track effects** (each track's inserts and channel strip, no sends, master or normalisation).
- 16-bit WAV exports are dithered (TPDF), identical on every export, instead of truncated.
- VOCALS PRESENT: right-click to choose where the singer sings (bars 1-2 or 3-4 of every 4, or bars 1-4 of every 8); keys, strings and guitar re-voice their top notes below the voice instead of moving every high note an octave down (a note that would rub against one already sounding drops out instead).

## 0.57.19

- Faster rendering (about 30% less CPU for playback and export): tracks hand their audio to the mixer a block at a time, silent tracks skip their work, the chorus runs only when it is turned up, the drum synth uses a sine table and the piano drops partials once they fall below -100 dB.
- Export: a file already under the ceiling is not measured twice for true peak (same result, quicker finish); Cancel still works at that step.
- Undo keeps at most 40 steps and about 256 MB, so long sessions with plugin tracks no longer grow memory without bound.

## 0.57.18

- Fixes: switching VOCALS PRESENT on an existing song reshapes the parts that had not changed; the counter melody checks the piano for its whole length (no semitone rubs left); a looped clip on a sub-bass or counter-melody track keeps its loop; VOCALS PRESENT shows only on the arrangement page.
- The first export after start matches every later one: the per-track reverb's levels no longer glide in over the first 10 ms.
- Sub bass: a new built-in voice, "Sub Sine" (a pure sine from zero phase with a 3 ms fade-in), replaces the filtered organ on new sub-bass parts.
- Bass: in four-on-the-floor genres a light kick sidechain on the bass (Neo Soul, Chill and the electronic genres keep theirs).
- String pads: each take picks its own voicing and whether long chords are struck again; identical takes over 20 regenerations drop (UK Garage 28 → 7, Disco 53 → 30).
- Every genre's build-up opens the keys' filter into the drop (an owned Tone automation; Techno starts darker).
- Track headers name the added parts ("SUB BASS · generated", "COUNTER MELODY · generated").

## 0.57.17

- Sub bass and kick: the sub is sidechained to the kick (ducked on every kick hit, sample-accurate on the kick's own notes, recovering in a quarter of a beat), and a sub attack within a 32nd of a kick hit starts exactly on it, its oscillator restarting at zero phase, so the two low ends neither stack nor flam.

## 0.57.16

- SUB BASS and COUNTER MELODY in the + track menu: added parts the arranger writes from the band and rewrites with every new bass, piano or lead.
  - Sub bass: the chord root under the bass between D1 and C#2, held while the bass plays and restruck only on a new root; mono and low-passed below 100 Hz; silent in intros, outros and breaks and before a drop's stop.
  - Counter melody: two-to-four-note answers in the lead's gaps, on chord tones a fifth below the lead, stepping down to a resting tone; never with a lead note, never a semitone from a held piano note; with VOCALS PRESENT it answers only where the singer rests.

## 0.57.15

- VOCALS PRESENT (beside GUITAR LEADS, saved with the project, off for older projects): the arrangement leaves room for a lead singer. In verses the lead and a solo guitar answer in the second half of each four-bar phrase, keys, strings and guitar stay below C6 and a little softer; in choruses the lead keeps its strong beats; in breaks it answers only. Intros, outros, kick, bass and drums stay as they are. No voice is generated.
- Returning verses and drops vary: odd returns and the final drop lift the lead an octave, the piano pushes bar-two chords an eighth early into silence, and a layer enters after eight bars (guitar on odd returns, strings on even ones). Harmony and hook stay the same.
- Transitions: genres whose build-up has no snare roll rise into the drop with a percussion riser over the last two bars (congas for Afro and Latin, toms for Soulful, Gospel, Disco and Neo Soul, a soft shaker for Deep and Chill), alternating between drops.
- WAV stems are dry (no inserts, sends, returns, master, normalisation or limiting), one per track that plays, all the same length; summed they give the dry mix. Every export starts at rest and the built-in piano and guitar voices seed their noise per note, so a render repeats sample for sample.

## 0.57.14

- Latin House: a new project starts on a Latin progression with a real tumbao bass (fifth on the and of two, root on four tied over the bar line, never on the one; four figures chosen by the take). Before, only a seeded GENERATE reached the Latin tables and a new project played the Afro bass under the montuno.
- Latin guitar plays its own two-bar montuno (three figures) on the chords the engine voiced, instead of the Afro guitar cells.
- Clave: Latin House plays the son clave 3-2 or 2-3; Afro House no longer plays the rim figure labelled "3:2 son clave", which was not a clave.
- Afro House: tempo range 120–124 BPM; a drier bass (no pumping octaves, no added pickups); the piano no longer always opens on the tresillo (four heads, the tresillo is one of them).

## 0.57.13

- Projects saved before 0.57.12 with the Keyswitch articulation profile: their keyswitches (C0 / C#0, a 1/32 tick, velocity 100) are recognised on load as the program's own, so the next pass replaces them instead of adding a second set. A musical C0 / C#0 with another length or velocity stays yours.

## 0.57.12

- Fix Latin montuno interplay with both audible and muted piano; keep locked articulation data and distinguish generated keyswitches from musical low notes.
- Preserve reverse and keyswitch ownership in loop sources across save/reload and timeline edits. Freeze retains its shared sample-memory reservation and decodes on the worker without duplicating PCM.
- Automate insert parameters on return A/B and master through the existing timeline lane editor, with named rack targets, Undo/Redo and project persistence.
- Effect chains show numbered insert order, serial connections and the current track/group/master/return signal path.

## 0.57.11

- Lead hook: the song's motif picks where the lead starts and the first notes of every phrase, so the same idea returns from section to section while the take varies rhythm and answers. REGENERATE on a lead clip gives it a new idea.
- Final return: in the last of several drops the hook sings an octave higher (when it fits), so the climax is a development, not only more notes and velocity.
- Afro / Latin interplay is weighted: a part keeps its accents (loudest hits, bar downbeats) and about one clash in four as an ensemble hit; only weak overlapping attacks give way. Latin guitar and lead no longer answer a muted piano.
- The break after the intro depends on the genre: Jackin', Piano Jack, UK Garage, Techno and Electro House go straight into the groove.
- Short notes keep their length under the live timing drift (staccato no longer shrinks into clicks).
- Mixer: with the mixer collapsed, hidden buttons no longer take width from LUFS.

## 0.57.10

- DEVELOP: the mirrored variant no longer crashes when earlier notes fall past the end of the next clip (it steps from the last pitch it produced); a destination too short for the theme says so; high notes fold by octaves instead of being clamped, so they stay in the key.
- Articulations touch only the takes a generation wrote, never a locked track; Dynamics keeps a locked CC1 curve.
- Techno / Electro lead passing tones come from the section's scale (D flat in C Phrygian, A flat over G minor in C Aeolian).
- A held note is checked through every chord change it crosses, comparing the whole chord (Cmaj7 to C7 is a change).
- The lead keeps the tail of a clip whose last bar is incomplete.
- Mixer: a low mixer no longer cuts the READABLE layout; with a wide browser BUS & SEND becomes its icon and READABLE / AUTO TAGS step aside so LUFS stays visible. Routing: "+N" opens the contributors that did not fit. Assistant: APPLY is ticked only after the project was changed, not after a B preview.

## 0.57.9

- REGENERATE on a bass clip now gives a new line: it used to change only the timing and dynamics, so in six genres every take had the same notes. The figure develops (other tones and pickups, same groove and anchors) unless a riff is pinned in the panel.
- Deep House and Chill keys: each take picks its own voicing (one inversion up or down), whether chord changes are pushed an eighth early and whether long chords are struck again on beat three. Identical takes over 20 regenerations: 54 → 11 pairs of 190.
- Techno and Electro House lead: the line takes another figure and contour every eight bars and passes through scale tones instead of only arpeggiating the chord; 12 different lines in 12 songs, 7 to 17 different notes per take (Techno used 4).
- Code: shared helpers replace eight copies of the note ordering and three of the band passes' dice; two voicing checks look only at nearby notes instead of the whole song. AddressSanitizer and UBSan run of the core tests: clean.

## 0.57.8

- Arrangement: after the intro the track no longer starts at once. A first break (no kick, the harmony alone) comes first, its length different from song to song (8 or 16 bars); its last two or four beats stop, and the groove lands after it.
- Target duration: when the form is too long by less than a phrase, breaks and builds can still lose four bars (Electro House at 3 minutes was 9 seconds over).

## 0.57.7

- Arrangement: a build-up always empties before the drop. The kick leaves for the last bar (often two, sometimes four), then the whole band stops for half a bar, a bar or (long builds) two bars, and the drop lands on silence.
- Forms without a build-up (Deep House, Disco, Neo Soul, Chill): a verse that runs straight into a drop lifts over its last eight bars, drops the kick for the last bar and stops before the drop.
- Long verses and drops move in waves instead of holding one level: they open a little lighter, climb, empty out in the middle (the kick rests for two or four bars and the answering parts leave, then everything returns) and end on their loudest eight bars.
- Arrangement view: louder notes are brighter inside melodic clips. Mixer: each strip shows its channel number.

## 0.57.6

- Harmony audit on all 16 genres: the piano no longer holds a note a minor ninth over a long bass note (in chords of four or more notes); the bass approach note avoids a semitone under a tone of the chord still sounding; the Dance Stabs lead stays within two octaves of its centre in each clip.
- Look: section names are filled labels in the section colour; wider colour strip on track headers; a taller fader cap with grip lines in the tall mixer; the status bar shows the track count and the device sample rate.
- A folded empty track that you resize keeps the height you give it.

## 0.57.5

- Header: each group of controls (song, generate, sections, harmony, feel) sits on its own panel; GENERATE SONG is the one amber action.
- Arrangement: tracks with nothing on the timeline fold to a slim row until selected; each section tints the lanes under it; a clip too narrow for its name shows only its colour.
- Mixer: AUTO / TRIM tags fit on one line, outlined, in their own room under the fader (a dot on short strips), so they never cover the fader or the names; the pan value is no longer hidden by A / B; LUFS shows — when stopped.
- Piano: in every four-bar phrase the third bar plays the first bar's rhythm again on its own chords, so the comping states an idea and answers it.
- Bass: before a change of root a short note on the last eighth can walk into the new root by a chromatic or scale step (often in Soulful, Gospel, Neo Soul and Disco, never in Techno).
- Lead: steps back where the piano strikes and speaks up in its gaps. Intros and outros play triads and sevenths; 9ths, 11ths and 13ths arrive with the body of the song.
- A pattern you choose plays as written, and HUMANIZE 0 means no timing drift.
- Fixes: the UI preview screenshots no longer catch the loading screen; the nightly build no longer cancels a release in progress.

## 0.57.4

- More human playing: bass, piano, guitar, strings, lead and percussion now sit slightly behind the grid (2–8 ms depending on the instrument) by an amount that drifts slowly from bar to bar, as a player does, instead of repeating the same micro-timing every bar. Kick and crash stay on the grid; Techno and Electro House get half the drift. Notes are never anticipated and held notes still end where they did.
- Strings: in a chord each voice enters on its own with its own velocity, and the top line sings a little more (before, the whole chord started as one block).
- Phrase dynamics: the first downbeat of every 4 bars leans in and the line swells slightly over 8 bars.

## 0.57.3

- Arrangement: the chord popover, the Circle of Fifths and the piano roll follow the harmony of the selected section when it has its own; the KEY caption is highlighted when a section overrides the song key.
- Feel: APPLY now also reshapes the lead, the band interplay and the voicings of the new take, and keeps the instrument articulations (before, a new feel bypassed them); an unchanged APPLY still leaves every part exactly as it was.
- Mixer: meter peaks hold a little longer and a click on a meter resets its peak and clip indicators. Inspector cards are separated more clearly.
- Faster graphic EQ window redraw.

## 0.57.2

- Harmony: a piano, strings, guitar or lead note held over a chord change now ends at the change when it does not belong to the new chord (the old chord no longer rings over the new one). Per 100 bars: Deep 9.5 → 0.6, Garage 7.0 → 0.5, Gospel 5.8 → 0.7, Dance Stabs strings 3.7 → 0.1.
- Code audit with AddressSanitizer and UBSan (core tests and the full UI smoke test): the only reports were two undefined behaviours in the bundled MP3 encoder, now fixed; MP3 output unchanged.

## 0.57.1

- Drums audit across all genres and the 80 factory grooves: one fix, the crash on a section downbeat no longer doubles a humanized crash a few milliseconds away (a flam in Techno and Electro House).
- Harmony audit across all genres: band parts no longer rub a semitone apart. A strings or guitar note a minor 2nd/9th from the piano moves an octave (or, when already doubled, drops), and a held lead note moves to the nearest chord tone that fits. Sustained semitone rubs per 100 bars: Chill 171 → 5, Soulful 106 → 2, Deep 86 → 1, Neo Soul 81 → 4, '90s 38 → 2, Gospel 35 → 2; pitch classes and chords unchanged.

## 0.57.0

- The lead melody is written per genre (random lead takes): the style's own rhythm cells, varied on every take; a 4-bar phrase (motif, answer, the motif moved with the chord, a held chord tone to close); stepwise lines with pentatonic colour in Soulful, Gospel and Neo Soul, chopped repeats in Jackin' and Funky, 3-3-2 calls in Afro, sparse long notes in Deep and Chill, anthem hooks in Piano House, montuno-like runs in Latin; staccato or legato and accents by style. Before, the lead jumped between chord tones in a two-bar loop in every genre. Pauses, the global octave, the NEW FEEL timing and lead presets are kept; Techno and Electro House keep their electronic lead.

## 0.56.1

- Mixer header: an AUTO TAGS button shows or hides the yellow AUTO / TRIM tags on the faders; EFFECTS is now MASTER EFFECTS; MASTER EFFECTS, READABLE and AUTO TAGS hide while the mixer is collapsed.

## 0.56.0

- Band interplay: in Latin House the piano montuno leads and guitar and lead answer in its gaps; in Afro House kick, bass and percussion keep the ostinato while guitar and lead take turns phrase by phrase.
- Ensemble voicing: strings chords make room for the lead's register, and a guitar chord no longer doubles the bass note in the low register (harmony unchanged).
- DEVELOP (musical tools): three answers to a theme you select, written into the next clip (same opening with a new ending on the next chord, an eighth later, or a mirrored contour), with preview and one Undo.
- VST articulations (track menu, for plugin instruments): dynamics on the mod wheel (CC1), keyswitches C0 long / C#0 short, or legato overlaps on generated clips.
- Every plugin editor opens under a bar showing where it works (PIANO → INSERT 2 → COMPRESSOR, RETURN A → REVERB · SHARED BY 5 TRACKS) with Show track.
- Mixer: VOL/PAN AUTO and TRIM badges (click opens the lane) and a READABLE mode with wider strips and larger controls. Bus & Send lists the tracks each group or return receives from (click to select) and shows the selected track's signal path.
- Native Compressor: the last 4 seconds of gain reduction drawn beside the meter. Assistants list their suggestions by track, in columns (what / now → proposed / why).
- Audit fixes: guitar and lead chords never add a tone the piano does not play; Freeze keeps the live level (and is refused while a compressor on the track listens to another track); long songs at high sample rates no longer risk the audio callback; lead notes out of range fold by octaves; switching EQ on/off ramps; recorded All Notes Off respects the sustain pedal; "Funky Dominant" plays two dominant sevenths. Random Chords in Afro House stay on its vamps (no diminished chords).

## 0.55.0

- Mix Assistant processes the sound: per-track EQ (high-pass by role, measured low-mid cut and presence lift), a native compressor inserted where a part has none (bass, lead, keys, your audio), reverb and delay send levels by role (kick and bass stay dry), and the kick sidechain on group A (amount by genre). Level trims as before.
- Mastering Assistant builds a master chain: a master EQ (new; 25 Hz high-pass and shelves from the measured or the reference balance), a glue compressor and a lookahead limiter that reaches the LUFS target (about -14 by default) under the dBTP ceiling. Mastering now changes only the master.
- New limiter mode of the Native Compressor: 1.5 ms lookahead brickwall, never above its ceiling.
- Every suggestion stays selectable, A/B-comparable and undone with one Undo; inserted effects are normal Native Compressors in the chain.
- Afro House drums follow the references: open hat on every offbeat, swung 16th shaker (60%), congas and bongos pushing just before beats 3 and 4, short supporting toms, sometimes a 3:2 clave on the rim, a backbeat of clap with snare or clap and rimshot taking turns; Afro bass lines play off the beat.

## 0.54.1

- Latin House harmony check: the piano montuno uses octave triads and close sevenths (it inherited the Afro quartal voicings, which clashed with its brighter chords); the bass keeps root, fifth and octave anticipations (no boogie or gospel walks). Notes outside the chord drop from about 22% to 7% on the piano and from 21% to 9% on the bass.

## 0.54.0

- Afro House and Latin House are two genres. Latin House (new) keeps the clave, cowbell, cascara, timbales and tumbao congas, a brighter harmony that moves every bar (ii–V, turnarounds, the Andalusian cadence, i–iv–V7), a piano montuno over a tumbao left hand and walking, anticipated bass lines, its own form (Montuno, Timbales break, Fiesta).
- Afro House is modern afro house: steady four-on-the-floor kick with small pushes, offbeat open hat, lightly shuffled shaker, syncopated tom/rim loops and bongos, an understated or syncopated clap and a light snare (no 12/8 bell); six new grooves; harmony on hypnotic minor and modal vamps with deep, rolling bass.
- Projects saved earlier keep their random or own drum beat (the drum pattern numbers grew).

## 0.53.2

- Dragging a clip with SNAP on, the clip itself now jumps to where it will land, grid step by grid step, instead of following the mouse and moving only on release; its starting place stays shown as a faint outline.
- Clip front edge on every track: after shortening a clip that touches the next one, the next clip can now be trimmed from its start (before, on generated tracks it could only be moved). The first front trim frees that track from the sections, as a clip move does.
- The timeline zooms in down to 1/32 steps (512 px per bar), the finest SNAP grid; the ruler shows the 1/32 lines and Auto snap reaches 1/32.

## 0.53.1

- SNAP: its tooltip now says what it does (it showed a generic text). SNAP on locks moving clips, their edges (also the new front edge) and the loop locators to the grid; SNAP off moves and trims freely; Shift now does the opposite in every one of those drags (before, Shift only freed them).

## 0.53.0

- Export ends with the music: an audio clip counts only the part it plays (its trimmed region), not the whole file, and the empty "Audio take" room added at the end for a long take is removed once the take is trimmed (also when an existing project opens). Before, a trimmed vocal kept the song running to the end of the original file, with silence.
- GENERATE SONG renews everything but the genre also with audio on the timeline: tempo, key, harmony and form change as without audio (before, an audio or handwritten track froze the form). Audio clips stay in place and keep matching their audio at the new tempo; the tempo field does the same.
- Deleting a handwritten MIDI track no longer reloads every instrument and sample: the tracks after it keep their loaded sound, moved down one place.
- Studio: changing SOURCE BPM of an audio clip turns Tempo Sync on, so the clip follows at once.
- Converting the returns to editable chains loads only the two return effects instead of reloading the whole project.
- Returns A / B are always editable effect chains, preset with Reverb on A and Tempo Delay on B (as in new projects): a project saved with the earlier fixed returns is converted the first time Bus & Send shows them, keeping its send and return levels (one Undo restores them). No more "Enable editable returns" step.
- Clips on audio tracks and added MIDI tracks can be trimmed from the front: drag the left edge to move the start while the end stays put. Audio starts later or earlier in its file (never before the file's start); MIDI keeps the remaining notes in time. One Undo.
- Samples take their own tempo when loaded on any track or dropped on the timeline: the ACID tempo of an acidized WAV (or its beat count), the beats of an Apple loop AIFF, a tempo in the file name ("Groove 124bpm.wav"), otherwise the measured tempo. SOURCE BPM no longer stays at the project tempo; the status bar says where the tempo came from.

## 0.52.0

- Stems and loops: dropping an audio file on the timeline opens the Studio on it, and the Studio now edits the audio clip itself. START / END (knobs or waveform handles) trim the clip in place, so leading or trailing silence goes away; new **TRIM SILENCE** finds where the sound begins and ends. TEMPO SYNC and SOURCE BPM stretch it to the project tempo; without Tempo Sync, TRANSPOSE / FINE change its speed and the clip length follows. New **GAIN (dB)** per sample (−24…+24 dB, saved with the project). Double-clicking an audio clip, the track's instrument button or the clip menu's **Edit in Studio** open the Studio on it. One Undo per change. A file dropped on the timeline is no longer dropped silently when you select another track while it is still being imported.
- Guide: the cover logo is a plain SVG that every browser draws the same; the in-app guide no longer shows the flag emoji as "GB" boxes.

- User guide and READMEs: every screenshot replaced with the current interface (arrangement, guitar lanes and lane mixer, piano, lead, sampler, recording, groups, AI composer, settings, inspector); guide text describes the new keys and the mouse-wheel behaviour.
- Windows About box: ASIO Compatible Logo beside the ASIO® trademark notice, as the Steinberg ASIO Usage Guidelines ask; the trademark lines no longer overlap the link buttons. ASIO is a registered trademark of Steinberg Media Technologies GmbH.
- MIDI editor: the ACCENT / HIT / GHOST / FLAM brushes no longer cover NOTES / LANES.

## 0.51.0

- Buttons are drawn as raised hardware keys everywhere (DAW, Studio, assistants, browsers): a lit top edge and a shadow, sinking when pressed. Main actions (GENERATE SONG, SEARCH, STUDIO, LOAD, Analyse) are graphite keys with an amber rim instead of a solid yellow fill; latched choices (Inspector sound source, SNAP) keep the amber frame and light up from inside; hover is a subtle warm tint. Knobs have a 3D cap.
- Knobs and mixer faders no longer react to the mouse wheel: scrolling over them scrolls the view, values change only by clicking and dragging.

## 0.50.0

- Target duration now drives generation: with a target, GENERATE SONG and NEW ARRANGEMENT build the form to that length within the tolerance (whole phrases first, then 4-bar steps; the tempo moves slightly inside the genre range only when needed). An empty field (shown as "auto") lets the generator choose, exactly as before. The target and tolerance fields are aligned with the rest of the bar.

- Timeline: dragged clips follow the mouse continuously, with a landing line and a bar.beat.tick tag at the snapped position; SNAP on/off button; grid Bar, 1/2, 1/4, 1/8, 1/16, 1/32 and Auto (by zoom); Shift inverts snapping while dragging; left/right arrows nudge the selected clips by one grid step (Shift: one bar); lighter clip-edge resizing.

- Audio: a loop or stem dropped on the timeline becomes an audio clip at the drop point on a new audio track; tempo and key are detected at import with a reliability (drums, voices and atonal material are reported as having no reliable key). The audio clip menu can make the audio follow the project tempo (pitch preserved) or key, restore the original, or set the project tempo or key from the audio so generated parts follow it.

- Sections: an Energy setting (Auto, Low, Medium, High, Peak) in the section menu; Low and Medium thin every generated part, High and Peak play the same notes harder.

## 0.45.0

- Mix and Mastering Assistants: measured values (integrated LUFS, true peak against the selected ceiling, sample peak, crest factor, correlation, difference from the reference, export QA, selected suggestions) are shown as cards with their scale; an Analyse → Review → Apply → Compare stepper shows where the workflow is; reports are coloured by kind (PASS, to check, measured, not checked, suggestions) with unchanged text; suggestion rows show their kind and applied state. The kick/bass EQ alternative now sits in the low band where the two parts were measured to overlap (60 or 115 Hz) instead of a fixed 100 Hz.

- Build-ups now rise: seeded per song and section, the bass usually leaves for the last one or two bars, the kick sometimes for the last bar, and the percussion grows from a softer start into the drop.

- Arrangement and harmony audit (new `arrangement_audit` test, every genre): about half of the sections leading into a drop now end with a one- or two-beat full-band stop (crash and reverse crash ring through), saved with the project. Held or on-beat accompaniment tones that fell outside both the key and the chord (fixed guitar colour tones over Phrygian/Mixolydian chords, a few piano tones) move to the nearest chord or scale tone; short passing and blue notes are kept. NEW FEEL now changes only timing and dynamics, never the notes, and works on Techno and Electro House too. Loud export: a 20 ms limiter hold removes the low-frequency gain modulation (two-tone IMD 0.199% → 0.003%); the mode stays hidden until a listening check.

- Reliability: MP3 export no longer passes empty encoder frames as a null buffer, WAV readers never receive a null stream, and the reverb editor no longer redraws its display while silent (found with AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer, also with hosted VST3 plugins).

## 0.44.0


- Regeneration variety audit (new `variety_audit` test over every genre): plugin-parameter automation now draws a different figure on each roll (LFO, ramp, steps, saw, random walk, swell, gate) with its own rate, depth and centre, and build-up sweeps vary their contour; a lane's own dice always writes movement. Strings takes choose register, voicing and bowing without hiding chord changes; Techno/Electro piano and guitar have a wider phrase vocabulary; drum lanes add per-take ghost notes and kick pushes without removing written hits; RANDOM CHORDS draws from a larger pool when a scale has few written progressions. macOS: engine tests no longer depend on the application dispatch loop or on bit-exact arm64 arithmetic.

- Windows: ASIO® support through the Steinberg ASIO SDK 2.3.4 interface headers (GPLv3 option), with licence, provenance and trademark attribution; ASIO Compatible Logo in the audio device dialog. ASIO is a registered trademark of Steinberg Media Technologies GmbH.

- Remove Vocal Studio completely (code, project data, tests, CI, packaging and documentation). Projects that still contain its data open normally; the data is dropped on save. Restyle the native EQ, compressor, reverb, delay and Bus & Send windows. Rewrite the Vocal Chops generator for jacking house: one-bar syncopated hook, echo bar, answer and 8th-note stutter, 16th roll at the end of build-ups.

- User-approved Assistant extension: default Project tab analyses the open arrangement without requiring an external WAV. Capture raw float mix before Transparent/quantisation and same-pass post-insert/fader track taps in full routing/detector context, using bounded private disk staging and the existing exclusive/cooperative export worker. Retain the File WAV flow and optional reference. Select concrete gain, existing track EQ and existing non-automated native compressor proposals; render/measure a temporary candidate, audition normalized original/proposal or project/reference pairs and apply a single Undo/Redo batch. Validate revision, target identity/current values, automation and replaced plugins; restore temporary native parameters after preview/error/Cancel. Report raw proposal TP/LUFS without promising optimal settings or fixed loudness. Normal export/Transparent, legacy/schema 7, routing DSP, generators and frozen vocals unchanged; no new dependency. See docs/ASSISTANT_PROJECT.it.md; updated Windows build and listening remain unverified.

- Fix English-only Mix/Master Assistant UI for Italian DAW users: route controls, titles, guidance, QA and worker errors through the existing translation catalogue/bindings; preserve technical units and user filenames. Cancel/invalidate stale analysis on language change and allow fresh analysis in the selected language; wrap instruction labels at readable width. Add Italian/English UI, worker-cancellation and bit-identical numerical/normalized-audio regressions. Other new languages retain English fallback. See docs/ASSISTANT_LOCALISATION.it.md; existing Windows preview f98b706 predates this fix.

- Windows Cancel preview verification: reuse the native MSVC x64 workflow; retain CTest JUnit logs and gate packaging on complete immediate/render/PCM/final/stem/routing/repeated/retry cancellation reports. Extend actual-button tests to a real VST3 effect (in addition to the instrument), verify instance preservation, and reproduce the old UI-waits-worker handshake with a finite, test-only probe. Add a prioritized user-PC Cancel checklist. Native MSVC x64 run 43184992493 PASS: CTest 22/22, export/Cancel 44+44+52, real VST3 effects 79, extracted EXE 11; downloaded ZIP/source/licence hashes verified. Finite old-wrapper failure mechanism reproduced on Windows; original user PC/vendor-plugin confirmation remains pending. No production DSP, schema, generator or vocal changes; public release stays NO-GO. See docs/WINDOWS_CANCEL_VALIDATION.it.md and .json.

- Phase 09 quality gate: fix reproduced late native focus loss after closing a tool by observing the existing bounded recovery interval and respecting another control explicitly focused with the keyboard; add deterministic before/after regressions. Bound the VST3 export/Freeze fixture to one bar instead of the default six-minute arrangement, retaining all assertions/timeouts. Run MASTER ASSIST in the existing native UI recipe and reject incomplete reports, with a CTest plumbing regression. Record current Linux release/UI/VST3/packaging/scoped-sanitizer evidence and a NO-GO verdict: Windows Cancel/native platform, hardware/listening and frozen vocal quality gates remain open. No DSP, project-schema, generator or vocal changes. See docs/RELEASE_GATE_PHASE09.md and .json.

- Phase 08: add local Mastering Assistant for selected rendered WAV mix/stems and optional reference, with configurable nonmandatory LUFS/True Peak/rate/depth targets, crest/headroom/tonal guidance and explicit vocal-stem audio-presence checks. Reuse the exact export TP16 scanner read-only, FFT/meters, native browser audition for bounded loudness-matched excerpts, track EQ and master inserts; provide access to the existing export menu. Keep file QA separate from aesthetic advice and current-project analysis. Cooperative background work, invalidation and preview ownership preserve project/Undo and another browser audition. No duplicate limiter, automatic edits, schema or Transparent/DSP changes. Linux tests and residual limits documented in docs/MASTERING_ASSISTANT_PHASE08.md; Windows Cancel validation remains open.

- Phase 07: add local deterministic Mix Assistant for explicitly chosen original mix/aligned stem WAV references, with sample headroom/near-full-scale warnings, stereo correlation, existing LUFS/FFT analysis and tentative kick/bass/spectral overlap guidance. Reuse mixer gain, EQ and Undo; show target/dB, audition one temporary A/B proposal and require individual Apply. Stream bounded inputs off callback with cooperative Cancel/error handling and discard obsolete previews. No automatic project render, uploads, new dependency, project-format or audio-engine/DSP/routing/vocal/generator changes. User approved progress with Windows/manual Cancel validation still pending. See docs/MIX_ASSISTANT_PHASE07.md for tests and limitations.

- Fix a reproduced export/freeze cancellation UI join: replace JUCE's progress wrapper (whose Cancel timer waits and may forcibly kill the worker) with cooperative UI polling, atomic progress and completion only after cleanup. Retain the engine/task through cancellation and guard normal app close; reuse retired-job cleanup. Add actual-button/message-dispatch regression and gated UI cases for immediate/render/PCM/final/stem/A-B/repeated cancellation, old-file preservation, PDC/plugin identity and retry, including a real VST3 fixture. Keep AudioEngine/Transparent/DSP/project format unchanged. Linux validation recorded in docs/EXPORT_CANCEL_FIX.it.md; native Windows fix tests pending under the no-push instruction.

- Publish the user-authorized Vocaltest test prerelease from **839f6e8**: native Windows MSVC x64 Release, CTest 18/18, common-return UI 33/33, compressor UI 16/16, cached pan repaint regression and extracted EXE pass. Downloaded artifact and public release ZIP hashes match. Stage/verify assets through a temporary Actions job after local upload 401; finish publication with the authorized local API after runner publish 403, then remove the temporary write-permission job. Stable Latest and main unchanged. See docs/VOCALTEST_PREVIEW_WINDOWS.it.md.

- Make A/B levels common across enabled tracks using existing return gains and uniform mixer activations, with turquoise/violet identities; preserve historic sends until explicit common-level editing, with Undo and no project migration. Fix a reproduced stale pan caption: automation repainted the child knob but omitted parent text until an unrelated A/B refresh. Add cached partial-repaint regression (FAIL before/PASS after). Redesign native compressor, reverb and delay editors using shared device styling and clearly labelled parameter diagrams; preserve DSP, effect state/IDs, vocal modules and Transparent. New revision validated locally on Linux; native Windows/manual quality checks pending. See docs/BUS_SEND_REVIEW.it.md.

- Verify the editable A/B returns and selectable compressor sidechain on native Windows MSVC x64 Release (2f7eb7a, Actions 43089785681): CTest 18/18, return UI 24/24, compressor UI 16/16, VST3 fixtures/export and extracted portable EXE pass without build or workflow fixes. Downloaded ZIP hashes, complete corresponding sources/licences and system-only DLL imports verified. Original visual-pan report remains open: automated toggle checks do not validate native mouse/DPI behavior or listening/hardware. See docs/VOCALTEST_PREVIEW_WINDOWS.it.md.

- Redesign Bus & Send with separate editable A/B return racks and numbered groups, explicit track/output labels, group membership and empty-group feedback. New UI projects start with removable native Reverb/Tempo Delay; reuse the serial insert host for add/remove/reorder/bypass/state/Undo. Preserve historical projects through an explicit conversion; new effect data require format 7 and an explicit current-host marker.
- Add selectable native compressor sidechain sources, compensated detector/input timing and separate source/return PDC. Clone return effects for offline export, sum used source/return/master tails in series, reset stale legacy echoes across modes and avoid unused rack MIDI accumulation. Preserve default internal compression, user compressor graphics, musical generators, vocals and Transparent staging/quantization. Refine compact compressor controls and native return parameter editors, including exact musical time/decimal-comma entry and correct short-delay startup. Fix the engine tests' missing shared-theme dependencies. Linux Release/CTest and focused GUI/DSP checks pass; original Windows visual-pan report and functional/listening approval remain open. See docs/BUS_SEND_REVIEW.it.md.
- Verify the phases 03–06 Vocaltest Preview on native MSVC x64 Windows Actions: Release, 18/18 CTest, native compressor/sidechain UI, VST3 fixtures and extracted portable EXE pass. Reuse the existing pipeline; correct only self-test menu selection and asynchronous browser-cancel waiting. Program ZIP includes corresponding sources/licences and only system DLL imports. Hardware/listening, vendor plugins and external vocal synthesis remain unvalidated; no official release. See docs/VOCALTEST_PREVIEW_WINDOWS.it.md.

- Integrated phases 03–06: fix a TSan-reproduced plugin-restore/PDC bookkeeping race by reusing the existing atomic maintenance request before entering the control gate. Fix reproduced sidechain source/timing/curve edit gain steps using a bounded, stereo-linked 10 ms splice from the last applied reduction. Preserve the legacy detector and stationary response, project fields, buffers and latency. Add combined native insert/sidechain/automation/state/Transparent export cancellation and overwrite coverage; complete the test-only allocation counter's nothrow replacements for sanitizer compatibility and fix stress-test shutdown to keep control-side Handoff collection active until the consumer drains. See docs/INTEGRATION_PHASES03_06.it.md and docs/WINDOWS_AUDIO_CHECKLIST.it.md for scoped validation and pending hardware/platform checks.

- Phase 06: extend existing group ducking with independent attack/release/curve and stable internal track sources; retain depth and historical kick defaults. Add reduction readouts to Bus & Send, 10 ms live depth ramps, bounded optional bus JSON fields and focused compatibility/routing/realtime/export/UI tests. No new latency, dependency, plugin routing, project schema, generator or vocal changes. See docs/SIDECHAIN_PHASE06.md for results and limits.

- Phase 05: add a stereo-linked native compressor to existing track/master inserts, with threshold/ratio/knee, attack/release, makeup, gain-reduction display, parameter smoothing and ramped bypass. Reuse insert automation, state, reorder and offline cloning without a project migration or new dependency. Fix a reproduced audio-side EQ vector allocation using fixed legacy-band storage. Transparent export, generators and vocal modules unchanged. See docs/DYNAMICS_PHASE05.md for validation and limits.

- Offline export now defaults to Transparent for new settings: stage the unclipped float render, measure True Peak, apply only the necessary uniform attenuation and quantize once. Configurable ceilings retain the historical -1 dBTP upper limit (-1/-2/-3/-6/-12 in the export menu); metadata, tails and timeline remain intact. Explicit historic guard preferences/positional API retain Legacy behavior. The optional Loud candidate is not exposed: its 0.199% two-tone residual fails the 0.1% admission gate. No realtime limiter, PDC, generator, vocal or project-format changes. See docs/OFFLINE_EXPORT_MODES.md for measurements and validation.

- Phase 04 Export & True Peak: correct BS.1770 K-weighting coefficients without changing rendered audio; improve final guarded-PCM verification with a wider-passband 16x estimator and 0.05 dB reserve; honour cancellation before publishing WAV/MP3 so existing files survive a last-progress cancellation. Preserve the existing optional guard DSP and default export sound. Add official-coefficient loudness tests, 36 guarded PCM cases and independent FFmpeg 32x verification. See docs/EXPORT_TRUE_PEAK_PHASE04.md for measured distortion, limits and remaining platform checks.


- Vocaltest Preview Windows x64 is available as a tested Actions artifact (run 42920754927, build 0649e93): MSVC Release, 15/15 CTest, native UI/WAV/MP3/VST3, vocal metadata/import controls and extracted EXE pass. The ZIP includes the exact configured JUCE source adaptations and complete app source/notices. External Windows guide synthesis and Windows 11 hardware/listening remain untested. No public release or tag.

- Fix the Windows late-focus regression exposed by the native VST test: restore missing JUCE focus when the DAW peer already owns native thread focus, without raising a background application or replacing an existing child focus. Keep foreground gating for native window activation and preserve the existing regression assertion.

- Run a branch-only Vocaltest Preview Windows x64 job in the existing Actions workflow, gated on native tests and extracted-payload verification. Bundle corresponding app/JUCE source, checksums and a non-developer quickstart without external singing runtimes. Native guide synthesis and Windows 11 listening remain unverified until separately tested; no tags or GitHub Releases.

- Prepare the Vocaltest Preview Windows x64 audit, native PowerShell build/test recipe and manual checklist. Portable staging includes verified GPL helper preparation source/licence and vocal setup guides; `package.py` supports a separate build directory and staging without ZIP creation. Native results are now recorded in docs/VOCALTEST_PREVIEW_WINDOWS.it.md; external helper archive review and manual Windows 11 checks remain separate pending gates.

- Approved Vocal Chops gate 02A: cancellable background file/preset/project sample preparation and recorded-take import, bounded PCM/peak reservations with configurable limits, and optional project-tempo slice grids with snap off. Existing source, MIDI and Undo survive failed/cancelled/stale requests; optional grid metadata defaults safely for old projects. No new dependencies or generator changes. See docs/VOCAL_CHOPS_IMPORT.md for verification and local performance.

- Vocal Chops phase 02: enforce the one-slice detector limit, isolate interpolation at sample-aligned cuts, and release monophonic retriggers on the stretcher output clock. Sync slices retain their full audible duration, including very short chops; MIDI All Sound Off now silences one-shot/slice voices on its channel. Existing editor, project schema and musical generators retained. See docs/VOCAL_CHOPS_PHASE02.md for audit, regressions, performance and remaining limits.



## 0.43.2

- Piano roll defaults to Select and restores that tool when re-entering the editor; scale highlighting, grid, reference track, MIDI lane and guitar note view persist.
- New CURRENT NOTES button hides active notes without changing MIDI or muting playback, revealing other instruments even at identical positions. Hidden notes cannot be edited in the roll; pitch fitting includes the reference notes.
- Chord cells follow the actual harmonic grid, including shifted clips; scale highlighting follows independent section harmony.
- Chord recognition covers full sixth, sus, add9, ninth, eleventh, thirteenth and 6/9 voicings. Equivalent sixth/seventh voicings use the written context only while it matches the actual notes. Analysis considers attacks and releases, ignores fleeting overlaps and never stacks a melody into a chord.
- Added chord regressions and native checks for persistent preferences, overlapping reference notes, protection against invisible edits and unchanged MIDI/Undo. See docs/PIANO_ROLL_REVIEW.md.

## 0.43.1

- Fixed generated one/two-bar loops becoming silent when full-section entry masks removed their entire source.
- Explicit Strings takes survive Apply and harmony edits while the new-song default is Off; changing the actual style to Off and generating a new song still respect the chosen default. Take provenance survives save/load.
- Correct nonzero-phase loop regeneration, including source preroll before beat zero, and align ruler chord cells with the harmonic phase actually played.
- Remove millisecond Lead fragments from competing humanized lanes and early downbeats before phrase rests.
- Techno/Electro guitar and Lead now respect their actual lane mute, level and octave controls.
- Avoid repeated primary guitar phrases in Deep and '90s House even when the ending fill differs, with bounded draws from the original genre engine.
- Add all-genre harmony/phase/scope/control regressions, 4,800 normalized phrase draws and real before/after guide-audio evidence. See docs/HARMONY_RECHECK.md.

## 0.43.0

- Fix the EQ Bell translation key collision with the drum bell label so the family validation and cross-platform builds can run.

- Develop all 15 genre arrangements with alternative section-role sequences, 16/32-bar DJ bookends and clean eight-bar mixing phrases including Lead. Add real orchestration/rest development, pre-drop breathing space and genre-appropriate organic fills; preserve authored forms, locks and layout-only MIDI reuse. Add dedicated arrangement, independent MIDI and native audio-window audits. See docs/ARRANGEMENT_REVIEW.md.

- Review all 15 genres: complete genre-specific harmonic phrases, compatible A/B development, manual-chord preservation and fewer repeated harmony draws.
- Fix electronic accompaniment chord timing and unintended Techno suspensions. Separate rhythm, melodic contour and replies; compare actual musical takes to avoid immediate repetition, with bounded faithful previews.
- Add all-genre regeneration, scope/lock, determinism, chord-boundary and musical-content diversity regressions. See docs/HARMONY_REVIEW.md.

- Professional parametric EQ editing: responsive controls below the graph, band selection, fine dragging, strict Hz/kHz/dB/Q entry, keyboard F/G/Q, undoable edits and reset that also bypasses cuts/notches.
- Calibrated stereo pre/post analyzer with the actual processing rate, saved display/response preferences and race-free atomic taps. Display curves and processing now share filter coefficients; compact controls preserve other custom bands.
- Bypassed EQ curves survive project saves without being re-enabled; native UI/DSP, concurrent capture and persistence regressions cover these workflows.

- Replace the EQ parameter strip with real Frequency/Gain/Q rotary controls, editable readouts, graduated arcs and a dedicated flat studio skin. Redraw all six filter glyphs from actual DSP responses, with labeled filter cards and native gesture Undo.

## 0.42.0

- Graphic EQ restyled to the app's flat studio theme: no neon glow, no decorative spectrum and no piano-key ruler; neutral grid, muted band colours and a compact parameter strip.
- FREQ, GAIN and Q are editable by hand: double-click a value, type it (frequency accepts `1k`/`2.5k`), Enter applies it, Esc cancels.
- Filter types are drawn as response icons with hover tooltips, replacing the BELL/LCUT/LSHF/HSHF/HCUT/NOTCH labels.
- Real-time spectrum analyzer: the original pre-EQ signal is shown in grey and the post-EQ result in cyan while the EQ is active, using a lock-free tap in the audio engine for the selected track.
- The EQ window opens at a safe size and position, fits the display and resizes with its content; the parameter strip can no longer be clipped.

## 0.41.0

- Professional Graphic Parametric Equalizer: complete redesign inspired by studio standards (FabFilter Pro-Q 3). Supports up to 16 dynamic bands with double-click canvas creation, quick shape pills (Bell, Low Cut, Low Shelf, High Shelf, High Cut, Notch), mouse-wheel Q factor adjustment, keyboard Delete/Backspace removal, individual band curve projections in 16 dedicated colors, multi-pass neon bloom composite curve with upward/downward gradient fills, piano roll musical octave ruler (C1-C8), floating dark-glass parameter HUD, and real-time audio-reactive spectrum analyzer.

## 0.40.0

- Interactive Graphic Parametric Equalizer: added an Inspector "GRAPH" button opening a dedicated floating window with a real-time frequency response curve, draggable nodes for High-Pass, Low Shelf, Mid Bell (with mouse-wheel Q bandwidth control) and High Shelf, interactive floating readouts, track selector, and bidirectional synchronization with inspector knobs and the audio engine.

## 0.39.0

- Independent section harmony: fixed phase alignment in electronic style generators so section-specific chords match the ruler, chord display and other instruments.
- Electronic and Techno variety: enriched generation algorithms for Techno and Electro House while staying true to authentic genre boundaries, adding distinct chord stab rhythms, expanded lead motifs and phrases, dynamic drum variations and rolling bass patterns across different seeds.

## 0.38.0

- Target duration sits after the song length and before New arrangement. A tolerance, five seconds by default, shows whether the song is on target, too short or too long. Zero is exact. The song and its tempo are not rewritten. The transport remaining time stays the playhead. Older projects open with the five-second tolerance and no target.

## 0.37.0

- Recovery snapshots rotate separately from the project file. After an abnormal quit you can restore or discard them; the original file is not replaced until you save.
- Opening a project lists missing samples and plugins once and can search a folder for samples without guessing plugins.
- Collect portable project writes an empty folder with relative sample paths. Plugins and SFZ maps are reported and not bundled.
- An optional target duration shows a timeline marker plus remaining or overrun time, without rewriting notes.

## 0.36.0

- The chord-editor circle title and the selected-slot line follow the interface language, without the em-dash separator.
- Piano-roll chord labels follow notes that actually sound together when they are a major, minor or seventh chord. Other lines keep the section harmony. Drum lanes are unchanged.

## 0.35.0

- Arrangement ruler chord labels follow the harmony at each beat and section, using the same names as the piano roll. Each label starts after that bar number and stops before the next numbered bar.
- Added MIDI tracks keep stable colours distinct from the factory palette, everywhere the track colour is shown.
- Clips on different tracks can be shift-selected and moved, copied, cut, pasted or duplicated together, keeping their timing, rows, locks and drum mapping.
- A clip can have its own name. An empty name still shows the section name. Names are saved, survive older projects and undo.

## 0.34.1

- Reorganized Track Inspector: track header badge with track color, subtitle, and compact horizontal row for Mute, Solo, and Lock Track controls.
- Reorganized Selected Clip card: clean section badge and balanced two-row action grid ([Edit MIDI] / [Regenerate] and [Loop] / [Lock Clip]), eliminating legacy button asymmetry while showing both vector icons and text.
- Retains standard UI color surfaces (Daw::surface cards over Daw::base) and original rotary potentiometer styling.

## 0.34.0

- Guide edits are consistent: resizing a section shifts automation and loop points after the section instead of scaling them, matching insert/move behaviour and free clips that stay in place.
- Section harmony is validated defensively: key, scale, degrees, chord count and chord steps are clamped and chord steps are snapped to 8/16/32/64 for every generator and the chord strip.
- NEW ARRANGEMENT keeps independent tracks carrying audio regions, loop sources, fades or expression curves instead of folding them and losing their metadata.
- Multi-boundary guide edits (delete/move) restore the original free clips if the second split fails; the piano-roll chord strip no longer loops forever for clips placed past the last section.
- Project loading validates MIDI pitch, velocity and lane values; loading a project with unusual section harmony values no longer produces a chord grid that disagrees with the UI.
- Includes the unreleased 0.33.0 work: section edits following the guide, section harmony across all instruments, MIDI-recording mute releasing notes, strings regeneration, synced sample region endings, PDC silence while delay lines are prepared, and plugin editor close without holding the audio lock. Builds on the verified 0.32.2 audit fixes.

## 0.33.0

- Section duration, move, delete, add and rearrange now move the music with the guide, including clips already detached from the grid, their automation and the loop.
- Chord edits, key, scale, progression, the guitar brush, the piano-roll chord strip, vocal chops and MIDI key signatures follow each section's own harmony when it is enabled.
- Muting a track during MIDI recording releases the sounding notes. Regenerating strings no longer switches the whole song to a pad. Synced sample regions end with the audio the stretch actually reads. Tracks stay silent instead of playing early while plugin delay compensation is still allocating. Closing a plugin editor no longer holds the audio lock across the native window.

## 0.32.2

- Fix export task cleanup, section harmony across all instruments, implicit-span audio regions, transactional split/delete and note budgets.
- Preserve tracks excluded from AI New Song, report failed section placement, and propagate cancellation through compilation and plugin hashing.
- Fix dense-MIDI panic delivery, PDC flushing/storage, non-finite metering, stopped-host parameter notifications and chord-popup lifetime.
- Harden legacy defaults, project saves, numeric JSON reads, live MIDI and plugin selection after rescans.
- Restore DAW keyboard focus after asynchronous native plugin-window hiding, while respecting new clicks, reopened editors and application switches.

## 0.32.1

- Complete missing translations for the new sampler, freeze, EQ, MIDI-expression and preview controls; keep tooltips in sync when switching language.
- Move LUFS readouts beside Effects and shorten the compact stereo LED meter so the displays remain separate.

## 0.32.0

- Implement the 18 improvements from the 0.31.21 PDF: audio-region conversion and fades, local feel, chord audition and section harmony, transition macros and extracted groove.
- Add native track EQ, kick-driven group sidechain, session track freeze, LUFS meters and an optional 4x true-peak export guard.
- Add ghost notes, per-clip MIDI expression, synchronised sample preview, spectral-note MIDI copying and section-scoped AI editing.
- Split timeline and visual audit compilation units; bound parallel native/sampler stem exports to two private engines. Schema 6 retains reads of schemas 1–5.

## 0.31.21

- Remove the redundant tooltip from the Harmony row.
- Section-opening crashes use the same two-beat MIDI duration as other crashes, bounded by the clip end.
- Add an explicit close button to the circle-of-fifths popup; the track-name tooltip explains double-clicking to open the inspector.
- Show source waveforms only for recorded audio regions, using each region's offset and duration. MIDI sampler clips show their notes without an unrelated full-sample overlay.
- The track-header gear opens Studio for samples, the loaded plugin editor for VST/AU instruments and the original controls for guide sounds; its tooltip follows the track's current source.

## 0.31.20

- Fix concurrent mix-state reclamation and reconcile live MIDI after plugin callback-lock contention or suspension, including sustain and channels.
- Preserve recorded audio offsets and durations through splitting, moving, copying and overwriting; keep long takes at their complete timeline duration.
- Partial regeneration retains excluded takes’ effective feel. Musical IMPORT MIDI immediately updates unlocked harmonic parts in one Undo step.
- Splitting a loop preserves its original period and phase for later extensions.
- Project schema 5 stores the new take data; schemas 1–4 remain readable. Schema 5 files require this or a later build. Older takes without region metadata retain their existing sample/MIDI representation.
- Add regressions for concurrency, live MIDI, WAV exports, long recordings, generation scope, persistence and the UI import callback.

## 0.31.19

- Density, Swing and Feel now update unlocked generated MIDI during playback, including Vocal chops. Updates are coalesced while dragging and support Undo/Redo.
- Fresh song, section, track and clip regenerations choose new genre-appropriate Density, Swing and Feel values and update the visible knobs; manual adjustments do not freeze subsequent takes.
- Preserve clip loop sources and periods and the Techno/Electro House renderer when applying controls or regenerating.
- Classic chord-menu, progression and voicing changes now apply to harmonic MIDI immediately. Correct minor-mode highlighting in the chord circle.
- New projects release native master effects. Correct Undo checkpoint grouping after history resets and remove duplicate instrument resets.
- Added per-genre, live MIDI, UI and native master-cleanup regressions; updated both guides.

## 0.31.18

- Refreshed arrangement clips, mixer and Studio with consistent controls and surfaces. Removed the extra transport meter, arrangement A/B snapshots and clip MIDI/WAV drag actions from the experimental UI.
- Quick Search (Ctrl/Cmd+K) includes a close button; interactive chord editing is available from EDIT CHORDS.
- Track Lock uses an outlined selected state and amber hover. Action buttons no longer retain an amber focus border after clicking.
- Changing the scale immediately regenerates harmonic MIDI, with track/clip locks and Undo/Redo preserved. Major, minor and Dorian transitions are covered by native UI tests.
- Swing and Feel now update generated MIDI immediately, retaining locked parts and Undo.
- Muting releases live notes and sustain on all affected MIDI channels; guitar/lead lane note-offs remain safe. Added audio regressions for mute, sustain and lane changes.

## 0.31.17

- Header key changes immediately regenerate harmonic tracks with the updated chords and one-step Undo.
- Project plugin restoration now loads sequentially and displays accurate progress between plugins.

## 0.31.16

- Piano roll auditions each pitch crossed while dragging notes.
- Added a persistent Scale Notes toggle to highlight lanes in the current key and scale.

## 0.31.15

- Preserve crossing MIDI clips when duplicating sections and absolute harmonic phase when regenerating split clips.
- Protect stopped VST processing during state capture; checkpoint current sound before sample/preset replacement, keeping failed loads transactional.
- Honor electronic lead octave controls and correct interface scale reporting and Studio tab translations.
- Add regression coverage for MIDI preservation, chord timing, octave transposition, stopped note-offs and native VST Undo.

## 0.31.14

- Keep Options available in fullscreen, align master/time readouts, outline the selected sound source and give Bus & Send a distinct routing icon.
- Show startup branding and project/plugin restoration progress.
- Prevent stale Linux VST3 FD callbacks during plugin replacement; keep nested event-dispatch snapshots independent.
- Reset sample audition controls on natural completion; remember note-map, envelope and audition-loop preferences; allow Studio resizing and restore its standard size on reopening.
- Develop later generated body sections with more supporting phrases/percussion and up to 12% higher velocities, preserving kick/bass, user patterns and locked parts. Add all-genre MIDI and early/late audio audits.
- Use a folded-page icon with the Arranger logo for .fga project documents.

## 0.31.13

- Give .fga project files a dedicated document-badge icon, distinct from the application icon, in Windows associations and macOS bundles.
- Preserve minor-major sevenths, diminished sevenths and dominant flat ninths in the shared guitar/lead chord adapter; use it for hand-entered guitar lanes too.
- Clarify the AI progression contract: 1–8 entries using zero-based degrees 0–6, with explicit errors for invalid values and no inferred renumbering.
- Align key-selector/export spelling and SMF signatures for Gb/Eb minor; retain exact modal names in readable MIDI metadata without changing the parent-signature policy.
- Add reference chord-quality checks, all 156 key/mode signature cases, AI boundary tests and real piano-roll insertion checks.

## 0.31.12

- Move Track/All automation scope into the parameter picker; keep the main toolbar compact and allow reopening the picker while lanes are visible.
- Fix master insert removal/replacement with an open native editor; preserve unrelated editors and support Undo/Redo.
- Enlarge the floating effects chain and hide it during plugin selection, restoring it after selection or cancellation.
- Add native UI regression coverage for repeated New Chords actions across save/reload cycles, automation scope and master insert editor lifetime.


## 0.31.11

- Keep generated chromatic chords rerollable across repeated Random Chords actions; store manual chord ownership explicitly and preserve legacy overrides.
- Refresh generated Techno Tone envelopes after song regeneration and remove them on genre changes; protect user-edited and locked lanes.
- Capture non-notifying state from the last active visible plugin editor at structural Undo checkpoints and on focus loss, retaining cached states for unrelated instances and mix gestures.
- Keep electronic harmony defaults consistent with the dedicated MIDI voicing generator; test repeated generation, project migration and native editor Undo.

## 0.31.10

- Fix the standalone core-test script with a source inventory shared by CMake; run the script and MIDI verification in CI.
- Align English/Italian documentation with 15 genres, master inserts, recording, latency compensation and existing test-build options; check guide versions against CMake in CI.

## 0.31.9

- Fix chromatic Random Chords presets and route electronic harmony dice through their genre pools; preserve manually authored chromatic slots.
- Use Aeolian Electro House progressions with seeded one/two-bar changes, voiced offbeat stabs and nearest-octave lead colour; vary Techno modes, vamps and section voicings with a protected native tone build envelope.
- Start UK Garage in minor harmony while retaining its broader regeneration pool.
- Repair AI pattern-end note tails and simultaneous Lead voices instead of rejecting the complete composition; report the adjustments.
- Refresh only changed plugin instances for structural Undo checkpoints, retaining complete state reads for explicit saves.
- Avoid redundant CC11 events and preserve mono-device master insert gain.

## 0.31.8

- Prepare fresh offline engines before their first export, preventing a crash at the default sample rate.
- Studio: audition and loop only selected MIDI notes; preserve selection through repeated octave edits.
- Remember mixer/inspector visibility, zoom and window state; add full-screen quit, Studio/sample-browser/automation close controls, clickable credits and first-launch donation information.
- Add selected-track/all-track automation views and show recognised progression names. Make clip-edge snapping follow the timeline grid.
- Add last/average/dominant pitch views and a background sample note/chord overlay.
- Add serial master VST3/AU inserts with state, bypass, ordering, Undo and complete-mix export support.
- Refine only techno/electro-house lead motifs and sparse piano/guitar support; document external sound customisation. Other genre MIDI and all rhythmic parts are unchanged.

## 0.31.7

- Fix cleanup of the unnamed registry value in the Windows installer test; app and installer behavior are unchanged.

## 0.31.6

- Fix the Pascal comment syntax that prevented the Windows installer from compiling. Includes the macOS 11 deployment-target fix from 0.31.5.

## 0.31.5

- Fix macOS builds incorrectly requiring the runner OS (macOS 26, or 15 for Arranger). Apply the macOS 11 deployment target before compiler initialization, including existing CMake caches.
- Verify both Intel and Apple Silicon deployment targets and bundle metadata before signing; align the documented minimum to macOS 11+.

## 0.31.4

- Refresh AI status/setup previews from source keys on language changes while preserving dynamic errors and user content. Isolate native self-test preferences from user settings.
- Register Windows .fga project icon, Open With and double-click handling; preserve existing defaults and user projects on uninstall.

## 0.31.3

- Add isolated piano-roll clip playback with its own temporary loop, live note editing and unchanged project mute/solo/loop settings.
- Preserve the verified complete native program format instead of replaying a conflicting parameter snapshot over it; retain other state-format fallbacks.
- Audition inserted/selected piano-roll notes through the assigned track while stopped, with automatic note-offs and no recording.
- Initialise VST3 factory host context before scanning and matching class indices, keeping the same context through component creation. Align scanner working directory/message-loop startup and persist per-plugin crash diagnostics with hexadecimal exit codes.


## 0.31.2

- Avoid repeated per-manufacturer duplicate reconstruction and binary hashing on the UI thread; persist verified binary hashes and warm missing hashes in the catalogue worker.
- Enumerate WaveShell native factories instead of trusting wrapper-only module manifests; retry old shell caches once.

- Fix electronic lead entry, vocal swing/chord fifths and AI genre examples; diversify electronic motifs and centralise their harmony/feel settings. Guard UI self-tests and electronic style tables.

## 0.31.1

- Audio-thread safety and audit clean-up. Parameter automation sets the value on the audio thread and notifies plugin editors from the message thread instead of calling into the host during processBlock. Sample loads and offline copies reserve delay-compensation storage only when a plugin, an insert or a synced sampler can add latency.
- Remove dead assignments: the per-song feel is not overwritten by the genre sound reset in applyGenre, and electronic genres skip the unused swing draw in varySongFeel. Electronic chord lookup runs once per bar. The auxiliary state line no longer re-translates already rendered text.
- No behavioural change to the music, projects or exports.

## 0.31.0

- Add dedicated Techno and Electro House arrangements: straight or syncopated bass, pulse/saw synth themes, electronic drums and distinct DJ-friendly forms. Clarify the existing Deep preset as Deep House. Piano, strings and guitar are not generated automatically for Techno/Electro House; explicit instrument requests and locked parts remain available.
- Serialize plugin states and restore large presets under each processor's callback lock instead of muting the entire engine. The callback never waits on those locks; affected effects temporarily pass dry audio and transitions are smoothed.
- Synchronize native editor creation/destruction with its processor. Show one canonical browser entry for duplicate plugin types and reuse an already loaded module for identical copies, preserving pinned aliases and distinct versions.
- Windows crash reports now include app version, exception code/address, module and offset, thread ID and a diagnostic minidump. The reported Ample Bass JF crash is under investigation; a confirmed vendor/host fault is not inferred from duplicate files alone.
- Include the 0.30.9 audit fixes and regressions for electronic harmony/locks, project persistence, slow plugin snapshots and Windows diagnostic output.

## 0.30.9

- Defensively bypass missing, mono or undersized delay storage without allocating on the audio thread; prepare delay lines during preset restoration as well. Add regressions for each invalid buffer shape.

- Fix sampler loop crossfades in both playback directions without reversing the secondary read or shortening the loop; extend crop boundaries to keep full-sample seams continuous.
- Resolve Vocal Chops harmony at each note onset, including free/chromatic chords. RND LANE now regenerates only the selected clip.
- Preserve AI prompt, session API keys, preview and running jobs when changing language; refresh controls in place. Add missing composer controls, chord-menu and export-error translations.
- Defer full automation UI refresh until mouse-up; rebuild only the edited track during MIDI erasing. Auxiliary windows skip unchanged full refreshes while keeping meters and recording controls live.
- Avoid allocating delay-compensation storage at startup. Reserve it on the control thread when installing a plugin or sample, including offline copies, so later dynamic latency changes never allocate in the audio callback.
- Add regressions for chromatic vocal harmony, forward/reverse full-crop seams, idle delay storage and composer state across language changes.

## 0.30.8

- Audit fixes from the 0.30.7 review: AI composer cancel no longer freezes (the watcher keeps cancelling until the request stops); changing a plugin or effect resets the automation lane target instead of pointing at a stale parameter; Vocal Chops now follow free/chromatic chords (circle of fifths) instead of the diatonic chord; the Inspector's Regenerate button works on Vocal Chops tracks.
- MIDI buffers start at 32 KB per track instead of 256 KB (lower idle memory). Automation curve drag and the MIDI eraser update only the touched envelope instead of re-normalising the whole project each pixel; publishing the schedule now copies once instead of twice.
- Automation lanes no longer copy the point vector every frame. Track and bus names render correctly with accents (UTF-8) in Studio and Bus & Send. Remaining hardcoded Italian strings routed through translation, and the AI panel now refreshes when the language changes.

## 0.30.7

- Follow volume automation on inspector knobs, mixer faders, instrument-toolbar volume and both master controls during playback. Preserve curves and base gain on visual updates; manual gestures trim the base without feedback or extra Undo entries.
- Animate pan, guide-sound parameters and sampler filters from their automation; notify hosted plugin editors of parameter changes.
- Restore the selected program before native plugin state to preserve private sound edits.
- NEW ARRANGEMENT reuses existing section MIDI and automation, retaining independent tracks, BPM, harmony and sounds without regenerating the song.

## 0.30.6

- Force a complete plugin rescan on manual request while keeping cached startup scans. Allow longer WaveShell/multi-plugin discovery and refresh old shell caches once.
- Add a local scan report listing recognised plugins and skipped containers with failure reasons; cover unchanged multi-class inventories with the isolated scanner fixture.

## 0.30.5

- Add DeepSeek, Groq and OpenRouter Free to AI composition, with current model suggestions and live cloud model discovery. Keep existing provider preferences and local Ollama setup.
- Add service setup help, free-tier limits, API-key instructions and third-party service/model notices in the IT/EN guides. Keep credentials separate per service and reject paid OpenRouter model IDs.

## 0.30.4

- Fix WAV export stopping after encoding options: open the destination chooser after the previous modal window has been destroyed.
- Restore hosted plugin state while processing is inactive, then reactivate and refresh channel buffers. Store the selected program when exposed by the plugin, alongside its native state and parameter edits.
- Cover encoding confirmation through file choice and rendering, playback suspension, legacy projects and a non-default instrument preset saved before Play.

## 0.30.3

- Scan linked plugin folders with canonical-path deduplication and cycle protection; ordinary subfolders remain recursive.

- Open newly loaded effect editors immediately and centred. Fix the plugin-browser UTF-8 separator. Mixer FX opens a compact, always-on-top effect chain for that track. Bypass and mix Undo/Redo reuse state without interrupting audio or restoring unrelated live plugin edits.
- Plugin editors can stay open together. The inspector keyboard button opens only the instrument; its dismiss control is smaller and blends into the header.
- WAV export supports 16/24-bit PCM at 44.1/48/88.2/96/192 kHz and remembers its encoding. Export and save destinations are remembered separately.
- MIDI and stem filenames include BPM and key; separate-track folders include a section timeline TXT. WAV tempo/meter metadata preserves full-arrangement tails as one-shots.
- Audio export suspends live playback and renders existing instruments/effects in their playback processing mode, avoiding silent duplicate plugin instances. Audio and editing recover after success, cancellation or error.

## 0.30.2

- Restore the pre-0.30 secondary-output layout for hosted instruments when reopening projects. Restrict main-bus routing to insert effects. Add release checks that open and play legacy project versions 1/2/3 with multiple VST3 instruments, indexed automation and saved native state, then save and reopen version 4.

## 0.30.1

- Studio: opt-in envelope display, immediate slice selection, draggable markers and reverse-aware waveform. Remove the empty-track clip hint while retaining double-click creation.
- Add eight serial VST3/AU effects per track, with instance aliases, bypass, reordering, editors and mixer FX access. Migrate legacy inserts and persist states and stable identities in format 4.
- Add a source-aware searchable automation picker, existing-curve reuse and up to 32 parameter lanes, including guide-sound controls and sample filters. Reordering and renaming preserve targets.
- Apply the full chain to export and latency compensation, retain declared tails and cancel obsolete asynchronous plugin loads after source/project changes.
- Move the macOS release build to the supported macOS 15 runner after GitHub disabled the macOS 14 image. Keep the universal Intel/Apple Silicon package and the same deployment target. Version 0.30.0 was not distributed.

## 0.29.0

- Inspector sound buttons take their width from the label, so Italian Suono guida stays whole. Captions, toolbar actions, section chips and clip titles shrink before they turn into an ellipsis.
- Track headers and the harmony strip keep the full name, repeated in the tooltip. Mixer strip names and the inspector title and sound scale down so Closed Hat, Tambourine and a long plugin name still read.
- A disabled action stays dim, and its label stays readable.

## 0.28.0

- Add an optional sparse Vocal chops part from + MIDI, with slice-aware regeneration, Density/Gate/Humanize controls, automatic voice slicing, MIDI-preserving slice remapping and AI slice-key context. Existing instrument routing and handwritten MIDI remain unchanged.
- Fix stale track references when splitting across section boundaries, duplicate track-regeneration Undo checkpoints, and Studio resolving sample assets before the selected track identity. Align the VST centring test with its existing asynchronous callback.

## 0.27.1

- The track-header automation button is the control the self-test clicks. A missed click no longer reads past the end of an empty lane, which crashed the Windows smoke test and stopped the Linux UI run.

## 0.27.0

- Mute is olive, solo is yellow and automation is magenta, separate from the track colours. Studio and the mixer use the same surfaces as the arranger, and a clipped meter is red.
- Pressed Studio buttons darken and hovered ones use the raised control colour. Each track header has a readable stereo meter with a peak hold and a clip light, a colour stripe, and a full-colour clip title. An empty clip, a track with no instrument and an empty mixer say what to do next.
- One type scale, icon actions with the words in the tooltip, and layout steps of 4 px. Interface size in options is an 80–200% desktop zoom. The window background matches the workspace.

## 0.26.1

- Moving a VST track or master volume during playback no longer silences the audio. The fader does not take a plugin-state snapshot on the audio thread, and the level still ramps.

## 0.26.0

- Studio draws the volume envelope on the sample waveform and follows the knobs live. Drag the start, end, fades and the attack, decay, sustain and release points; drag a segment to bend it. SHAPE scales the waveform by the envelope. Knobs stay in sync and the edits undo.
- Jackin' House tempo is 122–128 BPM, centre 125 (was 120–127, centre 125). A saved song below 122 rises to 122 when opened.

## 0.25.5

- The inspector close button is laid out with the track card, so every supported width, including Lead, still fits.
- The AI test ignores ALSA's missing-sound-device warning.

## 0.25.4

- The inspector close button sits inside the track card header: a 24 px rounded icon, subtle background, orange hover and a 2 px X.
- Full screen on Windows drops the native title bar instead of flickering back. F11 and the toolbar button share one toggle.

## 0.25.3

- Plugin state snapshots wait until processBlock has finished, including while the transport is playing.
- `--smoke-test` stays in the shipped app. A build without the harness exits instead of opening the window and hanging.

## 0.25.2

- The inspector close button sits centred in the header, with the same size and hover as the other icons and a clean vector X.
- Full screen hides the system title bar on Windows, macOS and Linux. F11 toggles it; leaving full screen restores the window.
- Fix the Linux GCC build: transport atomics are read with load() instead of copied into each other.

## 0.25.1

- First published build of the 0.24.0 and 0.25.0 changes (harmony, audio races, UI, shared chord theory, release self-tests). Record the vendored piano, guitar and lead edits so the engine check matches the plugins.

## 0.25.0

- The release build no longer contains the UI evidence harness. Turn it back on with FGA_SELF_TESTS.
- Guitar and lead share one scale and chord module. The arranger links only the family files it uses.
- Chord naming recognizes diminished, half-diminished, augmented and suspended sets, and voicings stay inside MIDI 0–127.
- Pentatonic tones for Locrian, harmonic major, Mixolydian b6 and Phrygian dominant stay inside those scales.

## 0.24.0

- Guitar and lead follow the piano's section extensions (sus, 6/9, 11, altered and funky dominants) instead of collapsing them to 7ths or 9ths.
- Chord names and the key menu use the key signature, so A major shows C#m7 rather than Dbm7. The circle of fifths keeps the current mode.
- Altered V is skipped when the scale has no perfect fifth. Chromatic numerals mark augmented chords.
- Transposing a selection does nothing if any note would leave MIDI 0–127.
- Export no longer adopts a half-edited project mid-render. Plugin state is not read from the audio lock while playing. Seek, play and loop no longer silence the callback. Sample audition skips repeated setup. A clipped export reports the peak.
- UI: minimum scale 0.85, repaint only while the arrangement or piano is clicked, fainter static 4/4, mixer name tooltips, shorter sampler readouts, icon names for assistive tech, and the composer window no longer stays above other dialogs.

## 0.23.15

- The first note of a section is visible again: the clip's inner margin no longer culls or covers it, and the section divider sits under the clips as a 1 px line on the exact boundary.
- The selected clip is a brighter fill without the white border around it.
- The AUDIO / MIDI menu (device, autosave folder, recover, metronome) has a header, 30 px rows and a minimum width; the audio device window is 920x640 and opens centred on the main window.

## 0.23.14

- A loaded plugin opens its editor automatically and centred; closing it is left to the user, and reopening a project still opens nothing.
- The guide gear opens the VST editor when the track hosts one, and the instrument panel otherwise.
- The plugin browser highlights the row under the pointer.
- Plugin state is serialised once and reused until it changes, so moving a control or the idle autosave no longer ticks the audio (the first gesture after a load still captures once).

## 0.23.13

- Status, save, open and plugin messages plus the file dialog titles are translated: they were fixed in Italian for every language.
- The crash that answers a filled section also lands on tracks detached by timeline edits, not only on the fixed form.

## 0.23.12

- The window fills the width again instead of leaving empty bands on a large screen, with a 700 px floor so very short windows cannot overlap their rows.
- Action buttons shrink to 85% before using an ellipsis, so labels such as GENERATE SONG stay readable.
- Chord names and the song length are cached and invalidated on change instead of being rebuilt from the project on every frame and timer tick.

## 0.23.11

- The window scales on the smaller axis and centres the 1440x980 canvas: a 1280x720 or ultra-wide window no longer clips the layout or stretches it out of proportion.
- Action buttons keep the theme's minimum text size and truncate with an ellipsis instead of shrinking below it.

## 0.23.10

- The kit answers every section that follows a filled one with a crash on its downbeat, and rebuilding with the stored seeds still produces the same take.
- Track names are project data: a track called Lead stays Lead in the mixer and inspector instead of being translated to Solista.
- Mixer strips created during the session get their tooltips like the ones built at startup.
- The status line, chord strip, editor title and song length use the theme's body size instead of JUCE's 15 px default.
- The user guide window fits screens smaller than 1100x800.

## 0.23.9

- GENERATE is labelled GENERATE SONG again and the caret lists the other scopes, so the main button states what it rewrites.
- Adding a section now generates it immediately instead of leaving it silent, and the guitar lane draws on the chord that actually plays at that point.
- Instrument windows keep their centre while fitting their content, never exceed the display, and the path that could crash when a window had no display is gone.
- The dark Windows title bar is applied only to real windows, and a crash log now records the stack.

## 0.23.8

- Restyled arranger: captions at 4.76:1 instead of 3.06:1, visible scrollbar thumbs, one GENERATE split button with a scope menu instead of four amber buttons, one primary action per row, signed dB scale in the mixer with the selected strip outlined, clearer piano-roll bar numbers, octave labels and velocity guides, instrument windows sized to their content and no truncated sidechain/genre labels.
- Full screen toggle (F11, Escape to leave) drops the window title bar, and Windows title bars now follow the dark theme on every window.
- Track names are project data and are no longer translated in the mixer.

## 0.23.7

- Make the missed-release input regression opt-in: a synthesised peer press is not reliably attributed to a JUCE window, so it no longer gates a release, and the Studio scenario now ends its take before requiring the first click because generation is disabled while recording.
- On macOS the interactive UI evidence (synthetic input, native window focus, layout assertions) is skipped; rendering, PCM/MP3, VST3 hosting, plugin catalogue and the full audio audit still run there.

- Read actual macOS session mouse buttons when recovering a hidden window’s missed release; JUCE’s cached mouse flags cannot detect that release. Keep active gestures and independently disabled windows protected.

- Commit final Piano range values before ending a drag, including a quick mouse release; preserve one Undo per gesture and ignore duplicate queued notifications.
- Make asynchronous close continuations portable to MSVC, initialise Cocoa focus tests in the foreground, and expose individual native failures in CI logs and annotations.

- Cancel AI and project-media work cooperatively, retaining workers until they finish; keep sampler settings alive independently of retired mix snapshots.
- Keep transport Stop and Studio accessible during recording, and validate Studio/AI selections across track deletion, reindexing and locks.
- Resume New, Open, recovery and update installation after successful Save As. Cancelling close or file selection leaves an active take untouched.
- Defer autosave until stopped/quiet and write an owned snapshot in the background. Bound JSON nesting/elements, MIDI input and project note totals; reject escaping relative sample paths.
- Preserve all eight MIDI Learn slots, show the Coach APPLY target, keep velocity/eraser Undo clean, and route large MIDI exports without channel collisions. Flag unverified legacy sample matches.
- Add bounded regression tests, pinned vendored-engine checks, and native VST/full offline audio audits on Linux, Windows and macOS.

## 0.23.5

- Recover a missed JUCE mouse release, hover, DAW activation and keyboard focus immediately after closing Studio, Mixer, AI Composer, instrument panels and VST editors, so the next click reaches its control.
- Restore Studio recording/import availability synchronously on close, using the same state rules as its audio controls instead of relying on the hidden panel timer.
- Add native regressions for repeated open/close cycles, first-click song generation, disabled-state safety and VST focus restoration.

## 0.23.3

- Hand the pointer back to the arranger when Studio closes.

## 0.23.2

- Refine labelled actions with vector icons and add rotary inspector volume/pan and home master/density/swing/feel controls, retaining editable values and Undo.
- Open the inspector by double-clicking a track header; use a compact close button and a tighter inspector layout. Highlight Studio, guitar-lead and mixer actions with matching icons.
- Extend each section header’s colour down its start line. Add right-aligned arrangement zoom and Fit Song beside Harmony.
- Replace the collapsed mixer caption with a stereo master meter, dB reading and peak hold; restore normal mixer strips when reopened.
- Click the transport position to switch between bars and elapsed time with remaining time. Arrangement ruler labels follow that choice while musical timing, snap, MIDI and project format stay unchanged.
- Update IT/EN guides, native screenshots and six-language hints. Add native checks for controls, Undo, real master audio, zoom and time conversion.

## 0.23.1

- Refresh Italian and English manuals for the current Arranger: Studio sample editing/audition/tuning, MIDI/audio recording, take import, track bounce, mixer sends and volume/pan/master/plugin automation.
- Replace outdated arrangement, mixer, Piano, sampler and settings screenshots with native captures. Correct troubleshooting, audio-input instructions, supported sample formats, migration and track counts; add quick navigation.
- Keep the family manual layout, embedded search and enlargeable images. Audio processing, MIDI generation and project format are unchanged.

## 0.23.0

- Remove the global engine mutex from the audio callback; control-side changes wait for a quiescent callback. Prepare replacement plugins outside that gate and snapshot/restore hosted state without concurrent processing.
- Record MIDI on a continuous clock through loop wraps, compensate device/plugin/alignment latency, preserve per-callback event positions across fragments and report queue overflow without a global panic. Bound guitar/lead and dense MIDI event storage/work.
- Publish playhead rate/loop data atomically; derive bar/click/count-in timing from the engine meter (the current project format remains 4/4).
- Apply snapped bus delays immediately and wrap interpolated delay reads. Keep live float headroom; sanitize non-finite values on every output route and clamp integer exports only.
- Add Studio stereo input/master WAV recording, finish/import/Undo, non-destructive latency trim, track bounce and six-language feedback. Audio input is opt-in and restored after the take. Extend sampler imports to 30 minutes/512 MiB decoded per file.
- Process hosted automation at exact breakpoint boundaries with bounded ramp intervals, preserving MIDI timing and plugin playhead positions. Extend and display PDC capacity to 262143 frames, with an exceeded-limit indicator.
- Migrate short/sparse legacy track arrays into silent stable slots while preserving notes and plugin assignments; reject ambiguous duplicate IDs and unsupported future schemas. Refresh guides, privacy and native regression coverage.

## 0.22.7

- Rebuild Studio to follow the supplied drawing: one full-width waveform, compact source/preset toolbar and slice/toggle row, two rows of five modules, knob/value/caption order and a lower keyboard.
- Remove the second waveform, separate zoom/position sliders and extra envelope diagram. Keep wheel/pinch/fit, trim, drop loading, every sampler parameter, audition/tuner, playable slices and Undo.
- Share the PDF’s flat palette, Inter, knobs and chips across Studio pages and Bus & Send. Use four mixer strips with aligned vertical dB faders/meters, Pan, M/S and dedicated return knobs.
- Refresh guides and native checks for single-wave navigation, functional controls, compact geometry, dB conversion, preserved MIDI and Undo.

## 0.22.6

- Move bus/group and effect-send management from Studio into a dedicated mixer panel.
- Add M/GA/GB output selection and A/reverb, B/delay send toggles to mixer channels. The panel adjusts send amounts, bus gain/pan/mute/solo, names and effect parameters.
- Keep existing project/audio routing; native checks verify real send changes, Undo, unchanged MIDI, compact strips and safe scrolling. Refresh IT/EN guides and six-language tooltips.

## 0.22.5

- Studio tuner measures the selected sample audio and displays detected note, cents and Hz during audition, MIDI input and song playback.
- Transpose and Fine edits are reflected in the reading; the MIDI trigger indication remains separate. Silence/noise have no fabricated note.
- Pitch analysis runs outside the audio callback; six-language tooltips and IT/EN guides explain tuning and source limits.

## 0.22.4

- Isolated Studio sample audition with Play, Stop and optional repeat; current sampler edits are heard live without changing song position or MIDI.
- Audition note feedback, lifecycle cleanup and localized tooltips. Sampler playback, track mixer and song transport remain separate.
- Use a plain ASCII separator in the Studio title to avoid a garbled character.

## 0.22.3

- Inactive Studio bus meters show localized Silence instead of special minus/infinity glyphs; active readings use numeric dB.
- Mouse-wheel and trackpad scrolling no longer change Studio parameters, bus levels, routing or menu choices accidentally. Waveform zoom/pan, scrollbar navigation and explicit drag/text editing remain available.
- Native regression verifies that scrolling leaves project data and Undo unchanged, including controls on inactive tabs. Documented recovery of a quiet kick without replacing its MIDI or sample.

## 0.22.2

- Open the sampler from the track inspector; sample-only targets in the sampler page preserve all-track MIDI recording and bus routing.
- Reorganize Studio into clear control groups with a persistent performance keyboard, note names, active-key/pad feedback and bus meters.
- Pointer-anchored wheel/pinch zoom, horizontal scrolling and double-click waveform fit.
- One-action transient/equal slicing with playable MIDI mappings, and an undoable sampler reset preserving file, notes and mix.
- Descriptive localized tooltips in Studio’s own window, respecting the global preference; updated IT/EN guides and regression checks.

## 0.22.1

- Local Ollama is the initial AI composer service; no API key is requested for local models.
- Automatically detect installed models with cancellable connection checks, normalize server addresses and explain missing models/server setup in the composer.
- Show Ollama memory/server errors, exclude cloud models from the offline list and lower local context memory requirements.
- Refresh IT/EN setup guides and privacy notes; add HTTP regressions for discovery, no-key requests and failures.

## 0.22.0

- Studio sampler: waveform trim, loops, envelope, filter, portable presets, slicing and independent tempo/pitch synchronization.
- MIDI recording: input device and virtual keyboard, count-in, overdub/replacement, quantization and undo.
- Two groups and two shared reverb/delay returns, using the same graph for playback and export.
- Verified sample collection and relinking, with backward-compatible project loading.


## 0.21.2 — 2026-10-26

- Pinned shared-module SHA and complete inventory checked offline and against its canonical source in CI; Lead included in default sync/check.
- Translation catalogs checked for duplicate keys, including multiline entries; intentional common/product overrides remain supported.
- Removed two shadowed translation rows, preserving intentional case-insensitive common overrides; restored complete Spanish, French, German and Portuguese loading messages.

## 0.21.1 — 2026-10-26

- Fix Piano's note-range slider in Harmony & Scales: both limit handles now appear at their actual positions and follow dragging, with the selected interval highlighted. The previous theme drew a stationary single-value handle although the MIDI limits changed.
- Native UI regression checks visible handles, hit targets, dragging both limits and the resulting MIDI. IT/EN guides explain the two handles.

## 0.21.0 — 2026-10-25

- Amber AI COMPOSER button with a new family sparkle icon and a separate composer window.
- OpenAI, Anthropic/Claude, Google Gemini and Ollama adapters, editable model selection, session-only API keys and cancellable background requests. Credentials and prompts remain in memory during HTTPS requests.
- The model writes actual MIDI motifs, transitions and arrangement sections; bounded validation, monophonic Lead, track mappings and nearest-bar duration fitting precede a reviewable preview.
- New-song and selected-track composition retain assigned instruments and mix. Targeted edits retain other tracks and locked clips, including independent timelines. APPLY supports optional playback, Undo and stale-project protection.
- AI projects retain their chosen 30–300 BPM outside factory genre limits, including save/load; choosing a factory genre restores its original tempo policy.
- IT/EN guides and privacy documents describe setup, API billing, Ollama, transmitted musical context and key handling. Local HTTP fixtures exercise real requests, failures and cancellation without API keys.

## 0.20.0 — 2026-10-25

- Click the section-name header to start playback from that exact position. Grid/clip clicks select and edit without seeking or interrupting playback; the numbered ruler retains cursor and loop controls.
- Undo keeps the selected clip when its timeline range is unchanged, independently of the playhead.
- Drum notes show their actual MIDI lengths and support right-edge resizing. Handwritten hits use the original generator gates, including two beats for Crash.
- Drum samples play their natural one-shot tails, in playback and private-copy audio export, matching the built-in kit. Forced transport stops still silence them.
- Instrument panels and VST editors stay on top until manually closed and reopen centred on screen.
- The main Piano Extensions selector immediately applies harmony changes, matching the original panel; both controls are checked against the resulting MIDI.
- Italian and English family guides document the updated interactions.

## 0.19.0 — 2026-10-25

- Handwritten MIDI tracks can be deleted from the inspector or track menu. Undo restores notes, routing, instrument/effect state and following tracks; generated instrument tracks remain protected.
- The inspector uses a compact panel icon. Hiding it returns its entire width to the arrangement; reopen it from the toolbar or with I.
- + SECTION opens a menu for Main, Intro, Breakdown, Build-up, Drop and Outro, inserting the chosen role as one undoable action.
- Mixer strips show the track name at the top and the built-in/sample/plugin selector at the foot, including compact strips.
- Piano/Bass/Strings controls sit inside the coloured playing frame with consistent padding.
- Regeneration automatically fits the song in the arrangement, or the clip length and generated pitch range in the MIDI editor.

## 0.18.0 — 2026-10-25

- Instrument panels open in a separate resizable window; the arrangement or MIDI editor stays in place, with playback and edits shared in real time.
- Add handwritten MIDI tracks with + MIDI (up to 32 tracks in total). They support piano-roll editing, built-in sound, sample/VST/AU, effects, automation, project persistence and stems; automatic generation preserves their notes.
- Rename tracks directly by double-clicking their inspector/mixer name, or through the existing track context menu. The inspector uses OPEN VST for the plugin editor.
- Lead global octave in the instrument panel, relative to the twelve lane offsets, using the same engine setting as Lead VST3/Standalone.
- Piano regeneration chooses a rhythm more distinct from the previous take, drawn from the original genre generator. Holds, accents and humanisation do not count as different attacks; saved takes and locked segments remain reproducible.
- Wider key display in the transport, including complete flat names such as Db.

## 0.17.0 — 2026-10-25

- Original Fase Groove Lead engine integrated as the eighteenth track: monophonic generation, shared harmony and chord duration, twelve phrase lanes, four guide synths, sample/plugin routing, automation and MIDI/audio stems.
- Existing seventeen-track projects load unchanged, with an empty Lead track appended. Original track IDs and MIDI remain stable.
- Inspector redesigned as compact track, sound, mix and clip cards, with a single-row source selector, clear labels and a contextual plugin editor. Existing actions, undo, collapse and resize remain functional.

## 0.16.2 — 2026-10-25

- The save / discard dialog on close, the messages and the rename box follow the Arranger's theme instead of the system default.

## 0.16.1 — 2026-10-25

- Loop in the ruler: drag its edges to resize it (snapped to the grid, at least one beat), drag the middle to move it, drag on an empty ruler to draw a new one; one undo per gesture, a click still moves the playhead.

## 0.16.0 — 2026-10-25

- New professional DAW look: centred transport with an LCD (position, tempo, metre, key), icon toolbar with tooltips, ruler with coloured section markers, clips with note previews, track headers with instrument icon and stereo meters, mixer with dB scale, stereo peak-hold meters and pan knobs, sectioned inspector, redrawn piano-roll keyboard. Nothing redraws while stopped.
- Updater and translations from the shared FaseGroove module (same checks and behaviour); two translation fixes (pt "OPÇÕES", it "Blocca A").

## 0.15.3 — 2026-10-24

- The piano comping now compiles from the Piano engine itself (one shared file); generated MIDI unchanged.

## 0.15.2 — 2026-10-24

- More varied piano: every new song (GENERATE SONG, a new genre) takes one of the genre's voicings and colours, and the random riffs answer the first bar with an early hit or a pick-up (Piano 0.31.3 engine).
- Vendored engines kept in step with the plugins by scripts/sync-engines.py; the Arranger's own engine changes are recorded in ThirdParty/ENGINE_PATCHES.md.

## 0.15.1 — 2026-10-24

- Every song already has automation: a new or opened project writes random automation on GENERATE SONG and when a track, section or clip is regenerated (switch it off in the lane menu).
- Automated lanes read in blue: lane title, lane menu, and the volume and pan of the inspector.

## 0.15.0 — 2026-10-24

- Automation beyond volume: track pan, master volume and hosted plugin parameters, drawn and edited like the volume lanes, undoable, saved and rendered in exports.
- Random automation (dice): build-up sweeps, risers, volume, pan and plugin-parameter moves following the sections; rolled again when the song, a track, a section or a clip is regenerated, respecting locks. On by default in new projects only.
- LOAD SAMPLE in the inspector opens and closes the sample browser; the browser can be resized and keeps its size.
- Drums and Guitar engines updated (Afro snare parts, audible random guitar grooves).
- Shared FaseGroove theme, circle of fifths and logo now come from the common module.

## 0.14.4 — 2026-10-24

- Lighter: the mixer, the instrument panel, the timeline and the piano roll redraw only what changes; instrument-panel knobs re-render the part once the gesture settles instead of on every step; translations are applied only when the language changes; fewer project copies and recalculations on every edit; the plugin settings stay idle when hidden.
- Drums and Guitar engines updated to 0.20.1 and 0.10.1. Generated music is unchanged.
- Unused leftovers removed (duplicate translations, controls that were never created, the old song-minutes field; old projects still open).

## 0.14.3 — 2026-10-24

- Loop: the loop button, L, section/clip loop and Ctrl+L switch the loop off again; a double-click on the ruler or the context menu clears the region. Undoable and saved with the project.
- LOAD SAMPLE in the inspector opens the built-in sample browser for that track.
- Track headers show the instrument in use: the plugin, the sample or the built-in sound.
- The inspector is rebuilt as one stable column.
- GENERATE SONG follows the current genre's form every time; timeline edits no longer freeze it; locked tracks and clips stay.
- Instrument panel changes re-render the part; harmony changes also re-render bass, strings and guitar (locks respected).
- MIDI editor: REGENERATE button (undoable). Pencil, select and eraser are icons.

## 0.14.2 — 2026-10-23

- Sample browser treats dot-prefixed files and folders as hidden on every platform, including Windows.

## 0.14.1 — 2026-10-23

- Fix Windows build of sample browser.

## 0.14.0 — 2026-10-23

- Sample browser (BROWSER, key B): your sample folders and favourites, saved; it reopens at the last folder. Breadcrumb, back/forward/up, search, type filter, sort by name, date, size or length, file info, preview with optional auto-preview, load by double-click, Enter, LOAD or by dragging onto a track. Folders scan in the background.
- Interface: one toolbar (editing tools on the left; GUITAR LEADS, INSPECTOR, BROWSER and MIXER on the right); the transport shows the position, LOOP and CLICK (metronome). The timeline has alternating track shading, bar and section lines, clearer A/M/S switches and a playhead marker; it no longer repaints while idle. The duplicate edit buttons are gone (the same commands are in the clip menu and on the keyboard).
- Engines updated to Piano 0.31, Drums 0.20 and Guitar 0.10; piano and bass, on separate tracks, no longer cut each other's notes.
- Playback: plugin delay compensation; loading a plugin or sample affects only its track; exports render on a private copy, so playback keeps going; edits while playing restart only the notes that changed; no clicks at loop wraps and seeks; plugin notes are released on stop, seek and loop; mono plugins play on both sides.
- Gapless MP3 export; a .fga opens from the command line or a second launch; closing asks to save; recovering the autosave no longer lets SAVE overwrite it; undo restores the right plugin states. Metronome on C, loop on L.

## 0.13.0 — 2026-10-22

- Drum grooves follow the song genre. Open hats, garage kicks, the deep rim and jackin' hats come from that style. Jackin' shuffle is 62%. The jack pocket stays: four-on-the-floor, clap or snare on 2 and 4, offbeat open hat, swung closed-hat accent and shaker.
- Guitar grooves draw both bars from the genre's own rhythm: offbeat stabs, short dance stabs, gospel eighths, laid-back space, and funk or jackin' sixteenths. A speaking accent remains in every bar.
- Piano riffs follow the song genre again. There is no new genre menu. House, '90s piano house and dance stabs keep the classic figures. The other styles each have their own riffs, and a new seed still writes a different one. Gospel chord dice walk by step. NEW RIFF keeps the genre's voicing and colour. String stabs are rewritten with the new riff. Guitar LEAD still uses the four-bar piano roll. Locked grid segments stay.

## 0.12.1 — 2026-10-22

- Jackin' House drums stay a jack groove on Generate Song, regenerate, random, variations and sections: four-on-the-floor kick, clap or snare on 2 and 4, open hat on the offbeats, swung 16ths around 56–62%, and a syncopated shaker. Tempo stays in 120–127. The beat does not turn into two-step, broken beat or garage.
- Song regenerate no longer pushes Jackin' up to 130 BPM or a triplet shuffle. Cowbell and tom keep playing through the phrase.
- Piano figures are the classic house riffs again, as in FaseGroove Piano 0.29.0. Genre no longer picks the piano rhythm, variation, fill, accent or progression. Regenerating piano or string stabs writes a different figure each time. A saved genre still opens and is ignored by the piano. Guitar LEAD keeps the four-bar piano roll. Guitar and drum genres are unchanged.

## 0.12.0 — 2026-10-22

- Strings play a harmony part in every genre that uses them. Pads and chord lines follow the progression through the verse, chorus and break, and they enter during the intro and outro instead of being removed from the arrangement.
- Regenerating the strings track, a section or a clip always writes notes. Jackin' still starts without a string bed; regenerating the strings track adds a pad. A locked track or clip is left as it is, and the part is saved with the song.

## 0.11.0 — 2026-10-22

- Plugin browser in the same style as the FaseGroove groove browser: manufacturers on the left, plugins on the right, search, favourites and recents. FaseGroove engines are the first group. A click loads the plugin; double-click or Enter closes the browser.
- Startup scan covers the default VST3 folders and one custom folder, including subfolders. The known-plugin list is saved as JUCE KnownPluginList XML. Unchanged files are not inspected again. Failed scans stay quarantined. RESCAN and RETRY FAILED stay in plugin settings.
- Each track can load one VST3/AU instrument and one insert effect. The project stores both plugins and their state.
- Random guitar grooves stay audible. Every bar keeps a speaking accent, plain 16ths cannot fall through the accent curve, and humanize cannot silence a hit. Ghosts stay quieter. Funky, jackin' and jackin' piano intros are no longer only a ghost scratch.

## 0.10.0 — 2026-10-22

- Piano random riffs, variations, breaks and build-ups stay in the song genre. Mix fills, accents and random progressions follow gospel, jackin', garage, afro, funky, neo soul and chill. House-family grooves keep their figures. The song genre drives this; the panel does not add a second genre menu.
- Engine panels no longer repeat the section menu or the track volume fader, and the piano panel no longer saves standalone `.fgapreset` files. Tempo, key, transport and export stay on the arranger. Stored parameters are unchanged.
- Guitar random grooves, turnarounds, section templates and mix fills stay inside the genre. Random patterns use that genre's voicing and lick; presets stay on the classic shapes. A slide on the downbeat is no longer dropped, and humanize no longer revoices every hit of the fourth bar.
- Drum fills, turnarounds and hat accents follow the genre. Garage, neo soul and chill keep their kick and hats in sections, and chill no longer gains a 16th shaker. A riff-seed change refreshes preset turnarounds, and Jackin' Piano no longer takes the Jackin' snare flam.
- Piano fills no longer index an empty scale run, and guitar-lead comping closes notes still ringing at the clip end.

## 0.9.0 — 2026-10-22

- GENERATE SONG also draws a new tempo inside the genre, density and swing within the style, and new 8-bar section lengths. Section order stays. Locks freeze the form; locked harmonic notes keep the key and progression.
- NEW CHORDS / RANDOM CHORDS write the new harmony into unlocked tracks. Quantise keeps note starts and ends inside the clip. Swing, density and humanize update the arrangement immediately. Split and paste no longer detach a timeline when the edit cannot fit.
- Duplicate a guide section with its notes. Humanize selected notes from the clip menu or the H key. Remove unused engine helpers that the arranger never called.
- GENERATE SONG chooses a different key, genre progression and bass figure. Locked harmonic notes retain the current harmony; partial regeneration stays in the song's harmony.
- Regeneration releases fixed groove/riff overrides, combines genre piano phrases, develops bass rhythm and draws fresh Jackin’ guitar patterns. APPLY preserves explicit settings and stored takes; locks, assignments, mix and untargeted notes remain.
- Regression checks compare piano/bass/guitar rhythms with feel disabled across all thirteen genres, including fixed presets and seeds; update generation feedback and IT/EN guides.

- Align distribution with Piano/Guitar/Drums: one platform ZIP plus Windows setup, a clean explicit runtime payload, linked guide resources and required licences. Consolidate CI diagnostics into one separate validation artifact.
- Track header clicks select without opening the engine; an amber gear beside Solo opens configuration. Add GUITAR LEADS to the main arrangement toolbar, preserving locks and Undo.
- Hide piano editing controls ignored by independent bass/string modes, guide controls ignored by samples/plugins, and duplicate routing/drum controls. Mode and sound changes refresh the available panel controls.

## 0.8.0 — 2026-10-21

- Persistent instrument catalogue grouped by manufacturer, ready immediately from the plugin selector. VST3 system/user defaults plus configurable personal folders; recursive discovery and path deduplication.
- Automatic first-launch and startup scans in the background. Cache unchanged VST3 bundles, detect updates/removals, and retain project assignments. Registered Audio Units remain available on macOS.
- Inspect plugin binaries in a child process with timeout and persistent failed/interrupted-scan quarantine. Settings include folder management, scan, cancel and retry controls in all six interface languages.
- Native integration checks for nested/overlapping paths, saved catalogue, unchanged-plugin reuse, updates, quarantine/retry and removal/rediscovery. Preserve the family settings layout, theme and existing manual loading.

## 0.7.2 — 2026-10-21

- Regeneration creates a persistent musical take for the requested song, track, section or clip, instead of mostly changing humanisation over the same riff. Track/song takes share a motif across sections and drum stems share a kit seed.
- Develop the selected bass figure with chord-safe root/fifth/octave answers and pickups, preserving its anchors and held notes. Save/reload, duplicate and deterministic APPLY retain the take.
- Fix RND LANE reusing the take on instrument pages. APPLY TRACK/CLIP still apply settings without rerolling; fixed presets, hand-edited grids and explicit riff seeds remain intentional constraints. Assigned instruments, mix, automation, locks and untargeted clips are preserved.
- Add musical diversity tests across all thirteen genres, scope isolation, repeatability and project persistence checks.

## 0.7.1 — 2026-10-21

- Family Windows setup: English/Italian wizard, Arranger branding, Start menu/optional desktop shortcuts and uninstall, adapted for the standalone application.
- Family update flow: download the matching package, INSTALL NOW / LATER / SKIP, silent setup upgrades, transactional portable replacement and automatic reopen.
- Stable Windows/macOS/Linux update ZIPs alongside versioned archives; preserve projects, samples and preferences. Verify GitHub asset SHA-256 before installation.
- Native updater rollback/integrity checks, real Windows install/upgrade/uninstall tests and updated IT/EN installation/privacy documentation.

## 0.7.0 — 2026-10-21

- Pointer-anchored wheel zoom in the arrangement and MIDI editors, keyboard zoom, horizontal/vertical scrolling and arrangement middle-button panning.
- Selection zoom and loop commands; manual navigation suspends playback following.
- MIDI note nudging, octave steps, cut, adjacent duplication and cursor-based paste with phrase boundary checks and Undo.
- Protect clip gestures from conflicting shortcuts; avoid empty Undo steps for note selection and duplicate history entries when generating into an empty track; retain the cursor for generation.
- Keep pasted and duplicated timeline groups fully selected for subsequent edits.
- Updated six-language tooltips, native checks and IT/EN Markdown guides.

## 0.6.0 — 2026-10-21

- Independent timeline clips: move/copy between tracks, split at cursor, cut/copy/paste, duplicate, delete and multi-selection on a track, with a snap grid and Undo.
- The Intro/Main/Break/Build-up/Drop/Outro lane is now an editable guide. Dragging guide edges or inserting/removing/reordering guide sections preserves clip positions and automation.
- Independent clips retain their full instrument MIDI editors, loop resizing, generation controls and WAV/MP3/MIDI export. Edited projects use .fga format 2; format 1 remains readable.

## 0.5.2 — 2026-10-21

- Resize each track vertically from the lower edge of its header. Independent saved heights, default reset by double-click, Escape cancellation and aligned automation lanes. MIDI and playback position are unchanged.

## 0.5.1 — 2026-10-21

- Drag clip edges to resize individual MIDI loops or section-header edges to resize every track together. Loop source is retained when shortening, repeated without time stretching when extending, saved in .fga and editable in the full MIDI editor. Overlaps are masked on the same track; Undo and Escape are supported.
- Resize the inspector by dragging its right edge and the mixer by dragging its header; dimensions are remembered. Double-click either resize area to restore its default size.
- Track Inspector header arrow collapses the side panel to a narrow restore rail, recovering horizontal track space; the arrow stays accessible while scrolling the controls.
- Mixer header button collapses the faders into a slim bar, recovering track space; SHOW MIXER restores the previous height. Existing MIXER/F3 toggles remain available.
- Click anywhere in an arrangement clip to place playback precisely; Play/Space starts there, and playback already running jumps immediately. Works after horizontal scrolling.
- Arrangement and MIDI rulers retain fractional beat positions. Seeking beyond an enabled loop continues from the chosen position; seeking back into it resumes looping.
- Native regression checks cover paused/live seeking, scrolling, loop exit/re-entry and starting inside held MIDI notes.

## 0.5.0 — 2026-10-21

- DAW workspace with side inspector, seventeen-channel mixer and master, dB faders, pan, mute/solo and master overload indicator.
- Bar ruler, Shift-drag loop locators, clip selection, double-click full MIDI editing, drag swap/copy, fit-to-song and playback follow.
- Fix loop persistence and section edits, automation timing on section resize, stale meters on pause, grouped MIDI movement at boundaries, dropped-file targeting, failed Save As changing the active path, cross-project undo history and slider keyboard edits missing undo.
- Faders update the audio mix without reordering or regenerating the entire MIDI on every movement. Updated IT/EN guides, tooltips and six languages; original family theme, fonts and instrument panels retained.

- Smooth live volume/pan transitions over 10 ms to avoid abrupt gain steps while moving faders.

- Handle disabled audio outputs without null-pointer access; newly assigned drum samples use the track MIDI mapping as their initial root note.

## 0.4.7 — 2026-10-20

- Jackin’: original-library chopped hooks, more articulated Wurlitzer bass, strings off by default and alternating percussive guitar in the requested funky/disco direction. Other genres remain unchanged.
- Audit includes full Jackin’ song and separate drum, bass and keyboard previews; four-seed regressions and user-enabled strings checked.

## 0.4.6 — 2026-10-20

- Correct drum balance for the original engine’s existing lane calibration: snare, clap and cymbals are no longer attenuated twice.
- New-project master at 0.45 and true-peak verification of all thirteen MP3 previews alongside full-song PCM checks.

## 0.4.5 — Genre sound palettes and band balance

- Thirteen curated palettes using the original keyboard, guitar and drum guide engines: genre-specific sounds, kit, tone, voicing, gate, effects, levels and instrument roles.
- Dedicated guide bass stays centred instead of inheriting keyboard note panning; low-pass follows its tone. User samples and VSTs bypass this guide processing.
- Piano/guitar answers and phrase-based string/percussion entrances reduce constant layering. User patterns, locked material, routing and manual MIDI remain editable.
- Full-song audit plus thirteen eight-bar MP3 previews and stereo bass checks.

## 0.4.4 — Family guide alignment

- Use the Piano manual's nine-chapter structure, language link, centered logo/screenshots, separators, control tables, recipes, FAQ style and creator/music closing in both manuals.
- Preserve the full Arranger instructions for instruments, MIDI editing, genre-specific forms, routing, automation and export inside the corresponding family chapters.
- Refresh screenshots from the verified 0.4.3 app. Native offline reader supports the original Markdown's centered image markup, italics and nested headings/lists.

## 0.4.3 — Track volume automation

- Optional volume lanes on all 17 tracks: draggable points, beat snap/free timing, curved segments, bypass, clear and undo/redo. Hidden and bypassed by default; hiding never mutes automation.
- Sample-accurate post-instrument gain for internal engines, user samples and VST/AU; shared playback and mix/stem WAV/MP3 export graph. MIDI notes/CC stay unchanged.
- Optional project fields preserve envelopes; old projects default to bypass. Section insertion, duplication, deletion and reordering move points with the musical material.
- Remove arranger-added note-velocity fades in intro/outro and organic lifts. Preserve original engine articulation and expression.
- Six-language controls/tooltips and adapted Markdown manuals. Core, persistence, native editing gestures and audio-envelope checks.

[Italiano](CHANGELOG.it.md)

## 0.4.2 — 2026-10-20

- Prevent guide-mix clipping in new songs with 6 dB more master headroom; audit raw peaks before encoding and reject non-finite audio.

- Club arrangements: progressive mix-in/out inside the song, working BPM ranges by genre, and groove-preserving soulful/organic lifts.
- Keep each song’s motif across sections; preserve the DJ phrase grid and harmonic continuity with odd chord counts.
- Correct sub-tick outro spill, factory grooves left over after a genre change, and inconsistent normalisation in MIDI/audio exports.
- Full-song MIDI/audio audit for all thirteen genres, reference Soulful MP3 and source-based arrangement notes.

## [0.4.1] — Unreleased

- Restore the Guitar family OPTIONS overlay: SETTINGS / ABOUT geometry, controls, links and credits.
- Add interface-size preference and optional GitHub release checks; preserve audio, guide, privacy and licence access.
- Reuse original IconButton transport, undo/redo, arrows and dice; align instrument grouping and control proportions with reference editors.
- Separate Branding as in the other apps and introduce an original track/clip symbol for Arranger.
- Add Italian README and Markdown changelogs; remove the separately invented HTML guide export.

## [0.4.0] — Previous development build

- Standalone Piano, Drums and Guitar engines, multitrack arrangement, MIDI editors and MIDI/WAV/MP3 export.
- Extended instrument panels, Piano musical tools, VST3/AU hosting and `.fga` projects.
