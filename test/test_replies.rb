#!/usr/bin/env ruby
# frozen_string_literal: true

# Checks how the engine replies while its input stays open, unlike in the scripted sessions, where the
# end of the input ends every search. Also checks what it prints for arguments that only do that.
# Exits with 1 if a reply is wrong, late or missing.

require 'open3'
require 'timeout'

# Much more than any of the replies should take, but less than they took with the bugs that these
# checks are for. CI machines may be busy.
SECONDS = 4

NINE_MOVES = %w[a2a3 a7a6 b2b3 b7b6 c2c3 c7c6 d2d3 d7d6 e2e3 e7e6 f2f3 f7f6 g2g3 g7g6 h2h3 h7h6 a3a4
                a6a5].freeze
# Moves for lines that are longer than the engine used to accept, and than it accepts now
SHUFFLES = (%w[g1f3 g8f6 f3g1 f6g8] * 1000).join(' ').freeze
ENDLESS = ('g1f3 ' * 200_000).freeze
MIDDLEGAME = 'r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R'
ANY_MOVE = /[a-h][1-8][a-h][1-8]/.freeze

# Sends `commands`, and returns the lines up to the one that starts with `prefix`
def replies(engine, commands, prefix)
  lines = []
  Timeout.timeout(SECONDS) do
    commands.each { |command| engine.puts(command) }
    engine.flush
    loop do
      line = engine.gets
      return [*lines, 'The engine exited'] if line.nil?

      lines << line.chomp
      return lines if line.start_with?(prefix)
    end
  end
rescue Timeout::Error
  lines << "No #{prefix} within #{SECONDS} s"
end

# Each check has its own engine, so that one that hangs does not affect the others
def check(name, commands, prefix, expected)
  engine = IO.popen([ARGV[0]], 'r+')
  lines = replies(engine, commands, prefix)
  passed = expected.is_a?(Proc) ? expected.call(lines) : lines.last.match?(expected)
  puts "#{passed ? 'ok' : 'FAILED'}: #{name}"
  puts lines.last(5).map { |line| "    #{line}" } unless passed
  passed
ensure
  begin
    Process.kill(:KILL, engine.pid)
  rescue Errno::ESRCH
    # It has already exited
  end
  engine.close
end

def uci(name, commands, expected)
  check("uci: #{name}", ['uci', *commands], 'bestmove', expected)
end

def xboard(name, commands, expected = /^move #{ANY_MOVE}/)
  check("xboard: #{name}", ['xboard', 'new', *commands], 'move', expected)
end

# Checks the exit status, and that all of `expected` is in `stream`, with nothing in the other one
def arguments(argument, status, stream, expected)
  output, errors, result = Open3.capture3(ARGV[0], argument)
  printed, other = stream == :stdout ? [output, errors] : [errors, output]
  passed = result.exitstatus == status && other.empty? && expected.all? { |text| printed.match?(text) }
  puts "#{passed ? 'ok' : 'FAILED'}: #{argument}"
  puts "    exit status #{result.exitstatus}", output, errors unless passed
  passed
end

def deepest(lines)
  lines.map { |line| line[/^info depth (\d+)/, 1].to_i }.max
end

abort('usage: test_replies.rb ENGINE') if ARGV.length != 1

rook_mate = '6k1/5ppp/8/8/8/8/8/R5K1 w - -'
modes = [/^ +play /, /^ +uci /, /^ +xboard /]
results = [
  # Arguments
  arguments('--help', 0, :stdout, [/\Ausage: /, *modes]),
  arguments('-h', 0, :stdout, [/\Ausage: /, *modes]),
  arguments('--nonsense', 1, :stderr, [/\Ausage: .*--help/]),

  # Limits
  uci('go mate looks for a mate in that many moves',
      ['position fen kbK5/pp6/1P6/8/8/8/8/R7 w - - 0 1', 'go mate 2'], /^bestmove a1a6/),
  uci('go mate ends if there is no mate',
      ['position startpos', 'go mate 2'],
      ->(lines) { lines.last.match?(/^bestmove #{ANY_MOVE}/) && deepest(lines) == 3 }),
  uci('go depth 0', ['position startpos', 'go depth 0'], /^bestmove #{ANY_MOVE}/),
  uci('go nodes 0', ['position startpos', 'go nodes 0'], /^bestmove #{ANY_MOVE}/),
  uci('go movetime 0', ['position startpos', 'go movetime 0'], /^bestmove #{ANY_MOVE}/),
  uci('a limit of 0 does not affect the others',
      ['position startpos', 'go depth 4 movetime 0'],
      ->(lines) { lines.last.match?(/^bestmove #{ANY_MOVE}/) && deepest(lines) == 4 }),

  # Positions
  uci('a FEN without move counters', ["position fen #{rook_mate}", 'go depth 3'], /^bestmove a1a8/),
  uci('a FEN without a move number',
      ["position fen #{rook_mate} 0", 'go depth 3'], /^bestmove a1a8/),
  uci('a FEN without move counters, with moves',
      ['position fen 6k1/5ppp/8/2p5/8/8/8/R5K1 b - - moves c5c4', 'go depth 3'], /^bestmove a1a8/),
  uci('no move for an invalid position',
      ['position startpos', 'position fen nonsense', 'go depth 3'], /^bestmove 0000$/),
  uci('no book move for an invalid position',
      ['setoption name OwnBook value true', 'position fen nonsense', 'go depth 3'],
      /^bestmove 0000$/),
  uci('a valid position after an invalid one',
      ['position fen nonsense', "position fen #{rook_mate} 0 1", 'go depth 3'], /^bestmove a1a8/),
  uci('no move for a position after an illegal move',
      ['position startpos', 'position startpos moves e2e4 e2e4 e7e5', 'go depth 3'],
      /^bestmove 0000$/),
  uci('a valid position after an illegal move',
      ['position startpos moves e2e4 e2e4', "position fen #{rook_mate} 0 1", 'go depth 3'],
      /^bestmove a1a8/),

  xboard('a new game after an invalid position',
         ['setboard nonsense', 'new', 'sd 2', 'usermove e2e4']),

  # Long lines
  uci('a very long game',
      ['position startpos', "position startpos moves #{SHUFFLES} f2f3 e7e5 g2g4", 'go depth 3'],
      /^bestmove d8h4/),
  uci('no move for a position that is too long',
      ['position startpos', "position startpos moves #{ENDLESS}", 'go depth 3'],
      /^bestmove 0000$/),
  uci('stop after a line that is too long',
      ['position startpos', 'go infinite', ENDLESS, 'stop'], /^bestmove #{ANY_MOVE}/),

  # Clocks. A move should take 2 seconds at most, but would take 5 or more if the engine did not know
  # its time, or thought that this was the last move before it gets more.
  xboard('a clock below zero', ['level 0 1 2', 'time -10', 'otim 500', 'usermove e2e4']),
  xboard('the move number of a FEN is not that of the session',
         ['force', 'level 40 0:40 0', "setboard #{MIDDLEGAME} w KQkq - 2 40", 'time 4000', 'go']),
  xboard('a session starts at level',
         ['force', *NINE_MOVES.map { |move| "usermove #{move}" }, 'level 10 0:20 0', 'time 2000',
          'go'])
]
abort("#{results.count(false)} of #{results.length} failed") unless results.all?
