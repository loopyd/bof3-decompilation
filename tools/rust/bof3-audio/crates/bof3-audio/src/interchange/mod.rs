//! Exchange complete editable media sets by logical name.
pub(crate) mod members;
pub(crate) mod midi;
pub mod reports;
pub(crate) mod wave;
use crate::{AudioError, AudioResult, catalog::SourceInput};
pub use members::{Delivery, Member};
use members::{Inputs, Outputs};
use serde::Serialize;

pub use crate::{
    bank::extraction::{Options as BankOptions, Report as BankExport},
    music::{
        bank::{Options as SoundFontOptions, Report as SoundFontExport},
        extraction::{Options as MusicOptions, Report as MusicExport},
    },
    xa::{
        Arithmetic,
        extraction::{Kind as XaKind, Options as XaOptions, Report as XaExport},
        packing::Padding as XaPadding,
        selection::InitialHistory,
    },
};

pub fn export_banks(
    sources: &[SourceInput<'_>],
    options: &BankOptions,
) -> AudioResult<Delivery<BankExport>> {
    let mut files = Outputs::default();
    let report = crate::bank::extraction::banks(sources, options, &mut files)?;
    files.finish(report)
}

pub fn export_soundfont(
    sources: &[SourceInput<'_>],
    options: &SoundFontOptions<'_>,
) -> AudioResult<Delivery<SoundFontExport>> {
    let mut files = Outputs::default();
    let report = crate::music::bank::export(sources, options, &mut files)?;
    files.finish(report)
}

pub fn export_music(
    sources: &[SourceInput<'_>],
    options: &MusicOptions<'_>,
) -> AudioResult<Delivery<MusicExport>> {
    let mut files = Outputs::default();
    let report = crate::music::extraction::songs(sources, options, &mut files)?;
    files.finish(report)
}

pub fn export_xa(
    sources: &[SourceInput<'_>],
    options: &XaOptions,
) -> AudioResult<Delivery<XaExport>> {
    let mut files = Outputs::default();
    let report = crate::xa::extraction::extract(sources, options, &mut files)?;
    files.finish(report)
}

#[derive(Default, Clone, Copy, Debug)]
pub struct RepackOptions<'a> {
    pub music: bool,
    /// For music, reuse the export override or leave `None` for initialized US pitch.
    pub pitch_context: Option<&'a [u8]>,
    pub padding: Option<XaPadding>,
}

#[derive(Debug, Serialize)]
#[serde(untagged)]
pub enum PackReport {
    Banks(crate::packing::Report),
    Music(crate::music::packing::Report),
    Xa(crate::xa::packing::Report),
}

impl PackReport {
    pub fn set_output(&mut self, name: String) {
        match self {
            Self::Banks(r) => r.output = name,
            Self::Music(r) => r.output = name,
            Self::Xa(r) => r.output = name,
        }
    }
}

pub fn repack(
    members: &[SourceInput<'_>],
    options: &RepackOptions<'_>,
) -> AudioResult<Delivery<PackReport>> {
    let mut inputs = Inputs::new(members)?;
    let mut files = Outputs::default();
    let report = if options.music {
        if options.padding.is_some() {
            return Err(AudioError::invalid(
                "pack: XA padding applies only to XA extraction roots",
            ));
        }
        PackReport::Music(crate::music::packing::pack(
            &mut inputs,
            options.pitch_context,
            &mut files,
        )?)
    } else {
        if options.pitch_context.is_some() {
            return Err(AudioError::invalid(
                "pack: frozen pitch context applies only to music",
            ));
        }
        if inputs.contains("audio.xml") && inputs.contains("bank.xml") {
            return Err(AudioError::new(
                crate::AudioErrorKind::Ambiguous,
                "pack: folder contains both audio.xml and bank.xml; input is ambiguous",
            ));
        }
        let root = inputs
            .contains("audio.xml")
            .then(|| inputs.xml("audio.xml"))
            .transpose()?;
        if let Some(document) = root.as_ref()
            && document
                .attributes
                .get("kind")
                .is_some_and(|k| matches!(k.as_str(), "xa_stream" | "xa_cue" | "xa_views"))
        {
            PackReport::Xa(crate::xa::packing::assets(
                &mut inputs,
                document,
                options.padding.unwrap_or_default(),
                &mut files,
            )?)
        } else {
            if options.padding.is_some() {
                return Err(AudioError::invalid(
                    "pack: --xa-padding applies only to XA extraction roots",
                ));
            }
            PackReport::Banks(crate::packing::banks(&mut inputs, root, &mut files)?)
        }
    };
    inputs.finish()?;
    files.add(
        "pack.json",
        serde_json::to_vec_pretty(&report)
            .map_err(|e| AudioError::new(crate::AudioErrorKind::Internal, e.to_string()))?,
    )?;
    files.finish(report)
}
