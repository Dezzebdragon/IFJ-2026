import ifj26.*

case class P(x: Int, y: Int)

def f(p: P): Int =
  p match
    case P(a) => a
    case _ => 0

@main
def main(): Unit =
  val ok = 0
