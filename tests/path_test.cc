// Copyright 2026 Google LLC
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include "path.h"

#include <gtest/gtest.h>
#include <string>

namespace {

TEST(PathTest, FinalExtensionPosition) {
  // No extension.
  EXPECT_EQ(Path("").FinalExtensionPosition(), 0);
  EXPECT_EQ(Path("/").FinalExtensionPosition(), 1);
  EXPECT_EQ(Path("foo").FinalExtensionPosition(), 3);
  EXPECT_EQ(Path("foo/").FinalExtensionPosition(), 4);
  EXPECT_EQ(Path("a.b/").FinalExtensionPosition(), 4);
  EXPECT_EQ(Path("foo.").FinalExtensionPosition(), 4);
  EXPECT_EQ(Path("foo...").FinalExtensionPosition(), 6);
  EXPECT_EQ(Path(".foo").FinalExtensionPosition(), 4);
  EXPECT_EQ(Path("...foo").FinalExtensionPosition(), 6);
  EXPECT_EQ(Path("a.b/...foo").FinalExtensionPosition(), 10);
  EXPECT_EQ(Path("foo. ").FinalExtensionPosition(), 5);
  EXPECT_EQ(Path("foo.a b").FinalExtensionPosition(), 7);
  EXPECT_EQ(Path("foo. (1)").FinalExtensionPosition(), 8);
  // A 9-byte "extension" (including the leading dot) is too long.
  EXPECT_EQ(Path("foo.toolongs").FinalExtensionPosition(), 12);

  // Has an extension.
  EXPECT_EQ(Path("foo.tool").FinalExtensionPosition(), 3);
  // An 8-byte extension (including the leading dot) is allowed.
  EXPECT_EQ(Path("foo.toolong").FinalExtensionPosition(), 3);
  EXPECT_EQ(Path("a.b.txt").FinalExtensionPosition(), 3);
  EXPECT_EQ(Path("foo.tar.gz").FinalExtensionPosition(), 7);
  EXPECT_EQ(Path("a.b/foo.txt").FinalExtensionPosition(), 7);
}

TEST(PathTest, ExtensionPosition) {
  EXPECT_EQ(Path("foo").ExtensionPosition(), 3);
  EXPECT_EQ(Path("foo.txt").ExtensionPosition(), 3);
  EXPECT_EQ(Path("foo. (1)").ExtensionPosition(), 8);

  // Double extensions.
  EXPECT_EQ(Path("foo.tar.gz").ExtensionPosition(), 3);
  EXPECT_EQ(Path("foo.tar.bz2").ExtensionPosition(), 3);
  EXPECT_EQ(Path("foo.base64").ExtensionPosition(), 3);
  EXPECT_EQ(Path("foo.gzip").ExtensionPosition(), 3);

  // "tar" is not a special extension.
  EXPECT_EQ(Path("file.tar").ExtensionPosition(), 4);

  // An 8-byte extension (including the leading dot) is allowed.
  EXPECT_EQ(Path("foo.toolong").ExtensionPosition(), 3);
}

TEST(PathTest, WithoutExtension) {
  EXPECT_EQ(Path("foo").WithoutExtension(), "foo");
  EXPECT_EQ(Path("foo.txt").WithoutExtension(), "foo");
  EXPECT_EQ(Path("foo.tar.gz").WithoutExtension(), "foo");
  EXPECT_EQ(Path("foo.base64").WithoutExtension(), "foo");
  EXPECT_EQ(Path("file.tar").WithoutExtension(), "file");
  EXPECT_EQ(Path("a.b/foo.txt").WithoutExtension(), "a.b/foo");
  EXPECT_EQ(Path("foo. (1)").WithoutExtension(), "foo. (1)");
  EXPECT_EQ(Path(".foo").WithoutExtension(), ".foo");
  EXPECT_EQ(Path("foo.toolong").WithoutExtension(), "foo");
  EXPECT_EQ(Path("foo.toolongs").WithoutExtension(), "foo.toolongs");
}

TEST(PathTest, TruncationPosition) {
  EXPECT_EQ(Path("abc").TruncationPosition(0), 0);
  EXPECT_EQ(Path("abc").TruncationPosition(2), 2);
  EXPECT_EQ(Path("abc").TruncationPosition(5), 3);

  // Avoid truncating in the middle of a multi-byte UTF-8 sequence.
  const std::string e_acute("a\xC3\xA9");  // 'a' followed by U+00E9.
  EXPECT_EQ(Path(e_acute).TruncationPosition(2), 1);
  EXPECT_EQ(Path(e_acute).TruncationPosition(3), 3);

  // Avoid truncating at or just after a zero-width joiner (U+200D).
  const std::string zwj_b("a\xE2\x80\x8D" "b");  // "a" + U+200D + "b".
  EXPECT_EQ(Path(zwj_b).TruncationPosition(1), 0);
  EXPECT_EQ(Path(zwj_b).TruncationPosition(4), 0);

  const std::string zwj_c("ab\xE2\x80\x8D" "c");  // "ab" + U+200D + "c".
  EXPECT_EQ(Path(zwj_c).TruncationPosition(3), 1);
  EXPECT_EQ(Path(zwj_c).TruncationPosition(4), 1);

  const std::string zwj_end("a\xE2\x80\x8D");  // "a" + U+200D.
  EXPECT_EQ(Path(zwj_end).TruncationPosition(2), 0);
}

TEST(PathTest, Normalized) {
  EXPECT_EQ(Path("a/b/c").Normalized(), "/a/b/c");
  EXPECT_EQ(Path("/a//b").Normalized(), "/a/b");
  EXPECT_EQ(Path("a/b/").Normalized(), "/a/b");
  EXPECT_EQ(Path("./a").Normalized(), "/a");
  EXPECT_EQ(Path("").Normalized(), "/?");
}

}  // namespace
