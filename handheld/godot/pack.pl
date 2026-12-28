#!/usr/bin/perl
# One atomic game update, without an editor import or a .godot cache.
# Godot 4.1.3 core/io/pck_packer.cpp, unencrypted PCK v2, alignment 4.
use strict;
use warnings;
use Digest::MD5 qw(md5);
use FindBin;

my %sources = (
    'quiver-deep' => [qw(project.godot main.tscn main.gd art.gd controls.gd dungeon.gd run.gd boss.gd save.gd)],
    'cairn-key'   => [qw(project.godot main.tscn main.gd controls.gd island.gd run.gd hud.gd trial.gd save.gd)],
);
my ($folder, $mode) = @ARGV;
die "Usage: pack.pl game [--list]\n" unless @ARGV == 1 || (@ARGV == 2 && $mode eq '--list');
my @files = @{$sources{$folder} or die "Unknown Godot game\n"};
chdir "$FindBin::Bin/../../$folder" or die $!;
-d 'game' && !-l 'game' or die "Unsafe game directory\n";
my ($index, $data) = ('', '');
for my $file (@files) {
    my $path = "game/$file";
    !-l $path && -f $path && -s $path or die "Missing or unsafe $path\n";
    next if $mode;
    open my $fh, '<:raw', $path or die "$path: $!";
    local $/;
    my $bytes = <$fh>;
    length($bytes) == -s $fh or die "Short read: $path\n";
    my $name = "res://$file";
    $name .= "\0" x (-length($name) % 4);
    $index .= pack('V/a* Q< Q< a16 V', $name, length($data), length($bytes), md5($bytes), 0);
    $data .= $bytes . "\0" x (-length($bytes) % 4);
}
if ($mode) {
    print "$_\n" for @files;
    exit;
}
print pack('a4 V5 Q< x64 V', 'GDPC', 2, 4, 1, 3, 0, 100 + length($index), scalar @files), $index, $data
    or die "Cannot write pack: $!";
close STDOUT or die $!;
