import ifj26.*

case class P(x: Int, y: Int)

def f(v: Int): Int =
  v match
    case P(a, b) => a
    case _ => 0

@main
def main(): Unit =
  val ok = 0
