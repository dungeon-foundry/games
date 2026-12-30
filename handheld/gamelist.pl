#!/usr/bin/perl
# Filter a Ports gamelist on stdin. Edit only selected fields, leaving the rest
# (including comments, attributes, CDATA and whitespace) byte for byte intact.
use strict;
use warnings;
use Digest::SHA;
use Fcntl qw(O_RDONLY O_NOFOLLOW);
use File::Spec;
use XML::Parser;

my %games = (
    'Siltwake'       => ['Action', 'Explore winding rivers and underground lakes. Spray eight materials, light oil slicks and blast through rock with gas.'],
    'Pocket Digger'  => ['Adventure', 'Dig tunnels through carrots and soil so the little rabbits can run home to their mother.', 'Pocket Digger contributors'],
    'Monster Garden' => ['Shooter', 'Jump between flower beds, shoot in eight directions and pierce rows of garden monsters.', 'Monster Garden contributors'],
    'Boom Caves'     => ['Puzzle-Game', 'Aim a bouncing bomb and set off a chain of blasts to free the purple puffs.', 'Boom Caves contributors'],
    'Duck & Cover'   => ['Action', 'Lay popping eggs, dodge the blasts and lead little ducklings home in a silly hat.'],
    'Bellforge'      => ['Action', 'Help a tiny knight wake three sleeping bells. Swing your sword, roll through foes and choose gifts from treasure chests!'],
    'Cairn Key'      => ['Adventure', 'Choose a Warrior, Archer or Mage. Hold A to attack and tap B to dodge. Cross the ruins and defeat the Cairn King!'],
    'Crate Quay'     => ['Puzzle-Game', 'Join a puffin in a yellow rain hat and deliver cargo across twenty little piers. Earn a star for every clear and three for the fewest pushes.'],
    'Quiver Deep'    => ['Shooter', 'Find every crystal and beat three bosses across nine stages. Tap A to shoot the ringed foe and B to dodge.'],
    'Sprout Spout'   => ['Puzzle-Game', 'Help an otter join the pipes, water sleepy sprouts and grow silly flowers.'],
    'Sunken Summit'    => ['Platform', 'Light three beacons, pick strawberries and guide a boat home through the fog.'],
    'Tiny Dungeon'   => ['Action', 'Cut through vines, dodge monsters and rescue your friends in a tiny dungeon.', 'Tiny Dungeon contributors'],
);

# Match each original field independently so custom names and descriptions survive.
my %stock = (
    'Siltwake.sh' => {
        # Recognize retired descriptions without shipping their text.
        desc => ['c32564311b7dfe1e0f76362ffa55d1dc676042efdbb539496501ffba7ec01378',
                 '516277fce87c4735e8f165811fbbd0270970bd6c3fa0d8e17ee261eef70180b0',
                 '237fec763fac02d47ae48921417fc9f588f8331e3655d3dbaaf386502d733ce1',
                 '71efa4dacf4277157917b19590f3592e32a39a012b51cdcdff466a92b93a634a',
                 'b34831fa534a820ffebfcd7417d022015814cfe6ee9c4dea5c6cf95289a37acc',
                 'a205a091a0a9f21023f6cea33a4474831c707ff978ae842d63fdc7682f749d6f',
                 '711f03c4fb732f74dcb8f8021539d1cec60b75c392588cfb89b122401f9afc86',
                 '0e03eee58060c50cf33272ad8cd429ff9161d071405c0233543f75944dee2bfe'],
    },
    'Cairn Key.sh' => {
        desc => ['Dig at three sparkling spots on the island. Find all three gems and open the treasure chest!',
                 'Beat the Cairn King and claim the island treasure. Tap A to swing, B to dodge and X to shoot. Sword hits refill your arrows.'],
    },
    'Quiver Deep.sh' => {
        desc => [
            'Explore a dungeon with your bow. Dodge monsters and find the way down.',
            'Tap A to shoot the ringed foe and B to dodge. Find a new bow and reach the glowing arch.',
            'Tap A to shoot the ringed foe and B to dodge. Choose a bow and beat three bosses across nine stages.',
        ],
    },
    'Bellforge.sh' => {
        desc => ['Help a tiny knight wake three sleeping bells. Swing your sword, roll past danger and send out a mighty chime!'],
    },
    'Crate Quay.sh' => {
        desc => ['Join a puffin in a yellow rain hat and deliver cargo across twenty little piers.'],
    },
    'Sunken Summit.sh' => {
        name => ['Butter Peak'],
        title => ['Butter Peak'],
        desc => [
            'Carry butter up a mountain of bread and make a giant waffle smile.',
            'Climb the sunken ruins with a pat of butter and wake the sleeping sun.',
            'Light three beacons, rescue fireflies and guide a boat home through the fog.',
        ],
    },
    'Pocket Digger.sh' => {
        desc => ['Dig tunnels, find sparkling gems and rescue friends hidden underground.'],
    },
);

my $migrate = @ARGV && $ARGV[0] eq '--migrate-summit';
shift @ARGV if $migrate;
my (%wanted, @launchers);
while (@ARGV) {
    my ($launcher, $image) = splice @ARGV, 0, 2;
    (my $title = $launcher) =~ s/\.sh$//;
    my ($genre, $desc, $developer) = @{$games{$title} or die "No metadata for $launcher\n"};
    push @launchers, $launcher;
    $wanted{$launcher} = {
        path => "./$launcher", name => $title, desc => $desc, genre => $genre,
        players => '1', developer => $developer, family => 'Pixel Arcade (sync-knulli)', image => "./$image",
    };
}

my @paths = @launchers;
push @paths, 'Butter Peak.sh' if exists $wanted{'Sunken Summit.sh'};
my @keys = qw(path name desc genre players developer family image);
my $xml = do { local $/; <STDIN> };
die "Expected UTF-8 gamelist.xml\n" if $xml =~ /\0/;
my (@stack, @edits, %entries, $root);

# Expat reports byte offsets, including the position just after a self-closing
# tag. Expand such tags without discarding attributes on the original element.
sub insert {
    my ($node, $text) = @_;
    my $at = $node->{end};
    if ($node->{empty}) {
        push @edits, [$at - 2, 2, ">$text</$node->{tag}>"];
    } else {
        push @edits, [$at, 0, $text];
    }
}

sub field {
    my ($node, $key) = @_;
    my $items = $node->{fields}{$key} || [];
    return unless @$items;
    die "Ambiguous <$key> in gamelist.xml\n" if @$items > 1 || $items->[0]{nested} || $items->[0]{xmlns};
    return $items->[0];
}

# Repair missing managed art, but keep a user's replacement under the same name.
sub can_update_image {
    my ($path, $prefix) = @_;
    $prefix =~ s/sunken-summit-gameplay/butterpeak-gameplay/ if $path =~ m{^\./images/butterpeak-gameplay-};
    $prefix =~ s/[a-f0-9]{16}\.png\z// or return 0;
    my ($hash) = $path =~ /\A\Q$prefix\E([a-f0-9]{16})\.png\z/ or return 0;
    die "Refusing symlink: images\n" if -l 'images';
    unless (lstat $path) {
        return 1 if $!{ENOENT};
        die "Cannot inspect $path: $!\n";
    }
    die "Refusing symlink: $path\n" if -l _;
    die "Unexpected artwork: $path\n" unless -f _;
    sysopen(my $file, $path, O_RDONLY | O_NOFOLLOW) or die "Cannot open $path: $!\n";
    return substr(Digest::SHA->new(256)->addfile($file)->hexdigest, 0, 16) eq $hash;
}

sub index_entry {
    my ($entry) = @_;
    my $path = field($entry, 'path');
    die "Missing game or folder path in gamelist.xml\n" unless $path && $path->{text} =~ /\S/;
    die "Ambiguous <path> in gamelist.xml\n" if $path->{annotated};
    my $name = $path->{text};
    $name =~ s/^\s+|\s+$//g;
    $name =~ tr{\\}{/};
    $name = File::Spec->canonpath($name);
    $name =~ s{^/userdata/roms/ports/}{};
    for my $launcher (@paths) {
        next unless $name =~ m{(?:^|/)\Q$launcher\E$}i;
        die "Ambiguous path for $launcher in gamelist.xml\n"
            if $name =~ m{(?:^|/)\.\./} || (lc($name) eq lc($launcher) && $name ne $launcher);
    }
    if ($name eq 'Butter Peak.sh' && exists $wanted{'Sunken Summit.sh'}) {
        die "Unverified previous launcher in gamelist.xml\n" unless $migrate;
        $name = 'Sunken Summit.sh';
    }
    return unless exists $wanted{$name};
    die "Duplicate or conflicting path for $name in gamelist.xml\n"
        if $entry->{tag} ne 'game' || exists $entries{$name};
    $entries{$name} = $entry;
}

XML::Parser->new(Handlers => {
    Doctype => sub { die "DOCTYPE is unsafe in gamelist.xml\n" },
    XMLDecl => sub { die "Expected UTF-8 gamelist.xml\n" if $_[2] && $_[2] !~ /^utf-?8$/i },
    Start => sub {
        my ($p, $tag, %attrs) = @_;
        die "Expected <gameList> in gamelist.xml\n" if !@stack && $tag ne 'gameList';
        die "Unexpected namespace in gamelist.xml\n"
            if $attrs{xmlns} && (!@stack || (@stack == 1 && ($tag eq 'game' || $tag eq 'folder')));
        $stack[-1]{nested} = 1 if @stack == 3;
        push @stack, {tag => $tag, text => '', xmlns => $attrs{xmlns},
                      start => $p->current_byte + length($p->original_string)};
    },
    Comment => sub { $stack[-1]{annotated} = 1 if @stack == 3 },
    Proc => sub { $stack[-1]{annotated} = 1 if @stack == 3 },
    Char => sub {
        die "Unexpected text in gamelist.xml\n"
            if (@stack == 1 || (@stack == 2 && $stack[-1]{tag} =~ /^(game|folder)$/)) && $_[1] =~ /\S/;
        $stack[-1]{text} .= $_[1] if @stack == 3;
    },
    End => sub {
        my ($p, $tag) = @_;
        my $node = pop @stack;
        $node->{end} = $p->current_byte;
        $node->{empty} = !length($p->original_string);
        if (@stack == 2) {
            push @{$stack[-1]{fields}{$tag}}, $node;
            $stack[-1]{after} = $p->current_byte + length($p->original_string);
        } elsif (@stack == 1 && ($tag eq 'game' || $tag eq 'folder')) {
            index_entry($node);
        } elsif (!@stack) {
            $root = $node;
        }
    },
})->parse($xml);

my $new = '';
for my $launcher (@launchers) {
    my $entry = $entries{$launcher};
    my $values = $wanted{$launcher};
    my $missing = '';
    my @fields = @keys;
    if ($launcher eq 'Sunken Summit.sh' && $entry && $entry->{fields}{title}) {
        push @fields, 'title';
        $values->{title} = $values->{name};
    }
    for my $key (@fields) {
        my $old = $entry && field($entry, $key);
        my $value = $values->{$key};
        next unless defined $value;
        next if $old && ($old->{annotated} || $old->{text} eq $value);
        if ($old && $old->{text} =~ /\S/ && $key ne 'path') {
            my $originals = $stock{$launcher}{$key} || [];
            my $match = $old->{text};
            $match = Digest::SHA::sha256_hex($match) if $launcher eq 'Siltwake.sh' && $key eq 'desc' && $match =~ /\A[[:ascii:]]+\z/;
            next unless (grep { $match eq $_ } @$originals)
                || ($key eq 'image' && can_update_image($old->{text}, $value));
        }
        $value =~ s/&/&amp;/g;
        $value =~ s/</&lt;/g;
        $value =~ s/>/&gt;/g;
        if (!$old) {
            $missing .= "\n\t\t<$key>$value</$key>";
        } elsif ($old->{empty}) {
            insert($old, $value);
        } else {
            push @edits, [$old->{start}, $old->{end} - $old->{start}, $value];
        }
    }
    if (!$entry) {
        $new .= "\t<game>$missing\n\t</game>\n";
    } elsif (length $missing) {
        push @edits, [$entry->{after}, 0, $missing];
    }
}
insert($root, $new) if length $new;

# Apply from the end so earlier byte offsets remain valid.
for my $edit (sort { $b->[0] <=> $a->[0] } @edits) {
    substr($xml, $edit->[0], $edit->[1], $edit->[2]);
}
print $xml or die "Cannot write gamelist.xml: $!\n";
