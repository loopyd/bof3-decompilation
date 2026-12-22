use bof3_audio::{
    AudioError, AudioErrorKind, AudioResult,
    catalog::{Asset, Catalog, Kind, Mode, Selector, Source, SourceInput},
    interchange::{
        self, BankOptions, Member, MusicOptions, RepackOptions, SoundFontOptions, XaOptions,
        XaPadding,
    },
    render::{self, EffectsOptions, Encoding, PcArchiveOptions, PcOptions, PsxOptions, Selection},
    verification,
};
use serde::{Deserialize, Serialize, de::DeserializeOwned};

use crate::buffers::Request;

pub(super) struct Delivery {
    pub files: Vec<Member>,
    pub report: Vec<u8>,
}

impl Delivery {
    fn new(files: Vec<Member>, report: &impl Serialize) -> AudioResult<Self> {
        let report = serde_json::to_vec(report).map_err(|error| {
            AudioError::with_source(
                AudioErrorKind::Internal,
                "cannot serialize audio report",
                error.into(),
            )
        })?;
        Ok(Self { files, report })
    }

    fn members<T: Serialize>(delivery: interchange::Delivery<T>) -> AudioResult<Self> {
        Self::new(delivery.files, &delivery.report)
    }
}

#[derive(Deserialize)]
enum Schema {
    #[serde(rename = "bof3.audio-request/v1")]
    V1,
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Envelope<T> {
    #[serde(rename = "schema")]
    _schema: Schema,
    options: T,
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Empty {}

#[derive(Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
enum Select {
    Asset {
        mode: Mode,
        kind: Option<Kind>,
        id: String,
    },
    MusicCue(u16),
}

#[derive(Serialize)]
struct Selected<'a> {
    schema: &'static str,
    source: &'a Source,
    asset: &'a Asset,
}

#[derive(Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
enum Export {
    Bank(BankOptions),
    Soundfont {
        id: Option<String>,
        allow_approximations: bool,
    },
    Music {
        id: Option<String>,
        loops: u32,
        allow_approximations: bool,
    },
    Xa(XaOptions),
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Repack {
    mode: Mode,
    padding: Option<XaPadding>,
}

#[derive(Deserialize)]
#[serde(rename_all = "snake_case", deny_unknown_fields)]
enum Playback {
    Psx(PsxOptions),
    Effects(EffectsOptions),
    PcArchive {
        sequence: usize,
        loops: Option<u32>,
        playback: PcOptions,
        allow_approximations: bool,
    },
    Midi(PcOptions),
    Xa(render::XaOptions),
}

#[derive(Deserialize)]
#[serde(rename_all = "snake_case")]
enum Codec {
    Wav,
    Ogg,
    Mp3,
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct Render {
    selection: Playback,
    encoding: Option<Codec>,
}

impl<'a> Request<'a> {
    fn parse<T: DeserializeOwned>(&self) -> AudioResult<T> {
        let request = serde_json::from_slice::<Envelope<T>>(self.options).map_err(|error| {
            AudioError::with_source(
                AudioErrorKind::InvalidInput,
                format!("invalid audio request: {error}"),
                error.into(),
            )
        })?;
        Ok(request.options)
    }

    fn no_pitch_context(&self) -> AudioResult<()> {
        if self.pitch_context.is_some() {
            return Err("pitch context requires music interchange or PC archive playback".into());
        }
        Ok(())
    }

    fn one(&self) -> AudioResult<SourceInput<'a>> {
        match self.sources.as_slice() {
            [source] => Ok(*source),
            [] => Err(AudioError::new(
                AudioErrorKind::NotFound,
                "missing media source",
            )),
            _ => Err("expected one media source".into()),
        }
    }

    fn pair(&self, description: &'static str) -> AudioResult<(SourceInput<'a>, SourceInput<'a>)> {
        match self.sources.as_slice() {
            [first, second] => Ok((*first, *second)),
            [] | [_] => Err(AudioError::new(AudioErrorKind::NotFound, description)),
            _ => Err(description.into()),
        }
    }

    pub fn catalog(&self) -> AudioResult<Delivery> {
        self.parse::<Empty>()?;
        self.no_pitch_context()?;
        Delivery::new(Vec::new(), &Catalog::from_sources(&self.sources)?)
    }

    pub fn select(&self) -> AudioResult<Delivery> {
        let options = self.parse::<Select>()?;
        self.no_pitch_context()?;
        let selector = match &options {
            Select::Asset { mode, kind, id } => Selector::Asset {
                mode: *mode,
                kind: *kind,
                id,
            },
            Select::MusicCue(cue) => Selector::MusicCue(*cue),
        };
        let catalog = Catalog::from_sources(&self.sources)?;
        let asset = catalog.resolve(selector)?;
        let source = catalog
            .sources
            .iter()
            .find(|source| source.source == asset.source)
            .ok_or_else(|| {
                AudioError::new(
                    AudioErrorKind::Internal,
                    "selected source missing from catalog",
                )
            })?;
        Delivery::new(
            Vec::new(),
            &Selected {
                schema: "bof3.audio-selection/v1",
                source,
                asset,
            },
        )
    }

    pub fn export(&self) -> AudioResult<Delivery> {
        match self.parse()? {
            Export::Soundfont {
                id,
                allow_approximations,
            } => {
                let options = SoundFontOptions {
                    id,
                    allow_approximations,
                    pitch_context: self.pitch_context,
                };
                Delivery::members(interchange::export_soundfont(&self.sources, &options)?)
            }
            Export::Music {
                id,
                loops,
                allow_approximations,
            } => {
                let options = MusicOptions {
                    id,
                    loops,
                    allow_approximations,
                    pitch_context: self.pitch_context,
                };
                Delivery::members(interchange::export_music(&self.sources, &options)?)
            }
            Export::Bank(options) => {
                self.no_pitch_context()?;
                Delivery::members(interchange::export_banks(&self.sources, &options)?)
            }
            Export::Xa(options) => {
                self.no_pitch_context()?;
                Delivery::members(interchange::export_xa(&self.sources, &options)?)
            }
        }
    }

    pub fn repack(&self) -> AudioResult<Delivery> {
        let Repack { mode, padding } = self.parse()?;
        let options = RepackOptions {
            music: mode == Mode::Music,
            pitch_context: self.pitch_context,
            padding,
        };
        Delivery::members(interchange::repack(&self.sources, &options)?)
    }

    pub fn verify(&self) -> AudioResult<Delivery> {
        self.parse::<Empty>()?;
        self.no_pitch_context()?;
        let (input, original) = match self.sources.as_slice() {
            [source, original] => (*source, Some(original.bytes)),
            _ => (self.one()?, None),
        };
        Delivery::new(Vec::new(), &verification::verify(input, original)?)
    }

    fn selection(&self, selection: Playback) -> AudioResult<Selection<'a>> {
        if !matches!(selection, Playback::PcArchive { .. }) {
            self.no_pitch_context()?;
        }
        Ok(match selection {
            Playback::Psx(options) => {
                let source = self.one()?;
                Selection::Psx {
                    source: source.name,
                    archive: source.bytes,
                    options,
                }
            }
            Playback::Effects(options) => {
                let source = self.one()?;
                Selection::Effects {
                    source: source.name,
                    archive: source.bytes,
                    options,
                }
            }
            Playback::PcArchive {
                sequence,
                loops,
                playback,
                allow_approximations,
            } => {
                let source = self.one()?;
                Selection::PcArchive {
                    source: source.name,
                    archive: source.bytes,
                    options: PcArchiveOptions {
                        sequence,
                        loops,
                        playback,
                        allow_approximations,
                        pitch_context: self.pitch_context.map(<[u8]>::to_vec),
                    },
                }
            }
            Playback::Midi(options) => {
                let (midi, soundfont) = self.pair("supply MIDI followed by SoundFont")?;
                Selection::Midi {
                    midi: midi.bytes,
                    soundfont: soundfont.bytes,
                    options,
                }
            }
            Playback::Xa(options) => {
                let (track, toc) = self.pair("supply a raw DATA track followed by its disc TOC")?;
                Selection::Xa {
                    source: track.name,
                    track: track.bytes,
                    toc: toc.bytes,
                    options,
                }
            }
        })
    }

    pub fn open(&self) -> AudioResult<render::Decoder> {
        let Render {
            selection,
            encoding,
        } = self.parse()?;
        if matches!(encoding, Some(Codec::Mp3 | Codec::Ogg)) {
            return Err("decoder sessions return PCM16 only".into());
        }
        render::Decoder::open(self.selection(selection)?)
    }

    pub fn render(&self) -> AudioResult<Delivery> {
        let Render {
            selection,
            encoding,
        } = self.parse()?;
        let encoding = match encoding {
            None | Some(Codec::Wav) => Encoding::Wave,
            Some(Codec::Mp3) => Encoding::Mp3,
            Some(Codec::Ogg) => Encoding::Vorbis,
        };
        let result = render::offline(self.selection(selection)?)?.deliver(encoding)?;
        let mut files = vec![Member {
            name: "render.wav".into(),
            bytes: result.wav,
        }];
        if let Some((name, bytes)) = result.encoded {
            files.push(Member {
                name: name.into(),
                bytes,
            });
        }
        Delivery::new(files, &result.report)
    }
}
