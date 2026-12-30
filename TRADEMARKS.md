<!-- Draft for the owner's review, written 2026-12-30. Not yet read by a trademark lawyer. Remove this line when adopted. -->
# The name "Cnoidal"

Cnoidal's code is free software under the GNU Affero General Public License, version 3: you
may copy it, change it and pass it on. The licence does not give you the name.

"Cnoidal"™ and the Cnoidal wave logo are trademarks of the project's owner, the copyright
holder named in [NOTICE.md](NOTICE.md). They are not registered. They exist so that a musician
who installs something called Cnoidal knows whose work it is and where to report a fault.

## Fine without asking

- Using the name to talk about this project: reviews, tutorials, videos, "made with Cnoidal",
  "presets for Cnoidal", "works with Cnoidal".
- Passing on this project's own builds, unchanged, under their name.
- Building it from unchanged source for yourself.
- Forking the repository to work on changes.

## Needs another name

If you give other people a version you have changed, as source or as a build:

1. Say that it is changed, by whom and when, and do not present it as the original. The
   licence asks for this in section 5(a), and this project adds it under section 7(c).
2. Give it a different name and logo. This project declines to license its name under
   section 7(e). "Based on Cnoidal" in a description is fine. "Cnoidal Pro", "Cnoidal 2" or
   "OpenCnoidal" as a name is not.

A renamed build also needs its own identity, or a host will load it in place of the original
in people's saved projects. Set these in `CMakeLists.txt` or on the `cmake` command line:
`CNOIDAL_PRODUCT_NAME`, `CNOIDAL_COMPANY_NAME`, `CNOIDAL_BUNDLE_ID`,
`CNOIDAL_MANUFACTURER_CODE` and `CNOIDAL_PLUGIN_CODE`.

## Not allowed

- The name or logo, or anything easily mistaken for them, as the name of another product,
  company, domain or account.
- Suggesting that this project endorses or supports your version or product.
- Selling goods under the name.

## Questions

Open an issue at <https://github.com/ajchieng/cnoidal/issues>.
