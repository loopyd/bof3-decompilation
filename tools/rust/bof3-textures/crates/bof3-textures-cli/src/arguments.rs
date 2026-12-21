use std::path::PathBuf;

use clap::{Args, Parser, Subcommand, ValueEnum};

#[derive(Parser)]
#[command(
    name = "bof3-textures",
    version,
    about = "Index, query, unpack, pack, and verify qualified BOF3 graphics"
)]
pub(crate) struct Cli {
    #[command(subcommand)]
    pub command: Command,
}

#[derive(Subcommand)]
pub(crate) enum Command {
    /// Report reviewed physical graphics fields without classifying opaque bytes.
    Ranges {
        #[arg(required_unless_present_any = ["stdin", "identity"], conflicts_with_all = ["stdin", "identity"])]
        input: Option<PathBuf>,
        #[arg(long, conflicts_with = "identity")]
        stdin: bool,
        #[arg(long)]
        identity: bool,
        #[arg(long)]
        json: bool,
    },
    /// Export Rust sources, required local crate sources, lockfiles, and build instructions.
    Package {
        output: PathBuf,
        #[arg(long)]
        source_root: Option<PathBuf>,
    },
    /// Export a directory package, or one PNG/APNG and its .bof3tex companion.
    ///
    /// Supply an original file for one source or an extracted root for several.
    /// Omit --target and --image to export the entire directory package.
    Unpack {
        /// Original file, extracted root or packed output tree for --package.
        input: PathBuf,
        /// New directory to receive the package or the pair.
        #[arg(long)]
        output: PathBuf,
        /// Logical name of a single file in directory mode.
        #[arg(long)]
        source: Option<String>,
        #[command(flatten)]
        selection: ImageOptions,
        /// Print the JSON export summary.
        #[arg(long)]
        json: bool,
        /// Re-export packed outputs whose bytes match this qualified edit package.
        #[arg(long, conflicts_with = "source")]
        package: Option<PathBuf>,
    },
    /// Repack a directory package, or a .bof3tex companion with --image.
    ///
    /// Provide the companion as INPUT and the edited PNG or APNG as --image.
    /// Verified archives are published together in a new output directory.
    Pack {
        /// Directory package or .bof3tex companion.
        input: PathBuf,
        /// Edited PNG or APNG for the companion supplied as INPUT.
        #[arg(long, value_name = "FILE")]
        image: Option<PathBuf>,
        /// New directory to receive every reconstructed source.
        #[arg(long)]
        output: PathBuf,
        /// Print the JSON reconstruction report.
        #[arg(long)]
        json: bool,
    },
    /// Publish a source-frame PNG from an edit package and explicit caller bindings.
    Frame {
        input: PathBuf,
        #[arg(long)]
        asset: String,
        #[arg(long)]
        context: PathBuf,
        #[arg(long)]
        output: PathBuf,
    },
    /// List game categories independently of current source support.
    Categories {
        #[arg(long)]
        json: bool,
    },
    /// Index an original US EMI or the qualified captured extracted-disc root.
    Index {
        input: PathBuf,
        #[arg(long)]
        output: PathBuf,
        #[arg(long)]
        source: Option<String>,
    },
    /// Query a fresh catalog. Source filters match substrings; other filters match exactly.
    Query {
        index: PathBuf,
        #[arg(long)]
        category: Option<String>,
        #[arg(long)]
        source: Option<String>,
        #[arg(long)]
        asset: Option<String>,
        #[arg(long)]
        storage: Option<String>,
        #[arg(long)]
        kind: Option<String>,
        #[arg(long)]
        palette: Option<String>,
        #[arg(long)]
        animation: Option<String>,
        #[arg(long)]
        dependency: Option<String>,
        #[arg(long)]
        evidence: Option<String>,
        /// Query logical bank records instead of physical files and EMI entries.
        #[arg(long)]
        records: bool,
        #[arg(long)]
        json: bool,
    },
    /// Report physical and logical coverage. Strict coverage fails while any required evidence is missing.
    Coverage {
        input: PathBuf,
        #[arg(long)]
        source: Option<String>,
        #[arg(long)]
        strict: bool,
        #[arg(long)]
        json: bool,
    },
    /// Report independent verification properties; incomplete verification returns exit 1.
    Verify {
        input: PathBuf,
        #[arg(long, conflicts_with = "package")]
        source: Option<String>,
        /// Compare this output directory with intent reconstructed from an edit package.
        #[arg(long)]
        package: Option<PathBuf>,
        #[arg(long)]
        json: bool,
    },
}

#[derive(Args)]
pub(crate) struct ImageOptions {
    /// Qualified catalog ID, or logical source with --offset and --length.
    #[arg(long, requires = "image", conflicts_with_all = ["package", "source"])]
    pub target: Option<String>,
    /// Write texture.png or texture.apng alongside texture.bof3tex.
    #[arg(long, value_enum, requires = "target")]
    pub image: Option<Format>,
    /// JSON bindings, required for APNG and ambiguous still images.
    #[arg(long, requires = "target", value_name = "FILE")]
    pub context: Option<PathBuf>,
    /// Zero-based EMI entry for a source location. Omit for executables.
    #[arg(long, requires = "target")]
    pub entry: Option<usize>,
    /// File-relative byte offset of the complete classified extent.
    #[arg(long, requires_all = ["target", "length"])]
    pub offset: Option<u64>,
    /// Byte length of the classified extent.
    #[arg(long, requires_all = ["target", "offset"])]
    pub length: Option<u64>,
}

#[derive(Clone, Copy, ValueEnum)]
pub(crate) enum Format {
    Png,
    Apng,
}
