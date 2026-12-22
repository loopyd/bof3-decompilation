//! Development evidence for narrowing the guest audio driver. No pruning authority.
#![cfg(any(test, feature = "reference"))]

pub mod closure;
pub(crate) mod events;
mod flow;
#[cfg(test)]
pub mod retirement;
pub mod roots;
pub mod trace;

#[cfg(test)]
mod tests;
