import ifj26.*

def f(v: Double | String | Boolean): Int =
  v match
    case 1.5 => 1
    case "x" => 2
    case true => 3
    case _ => 4

@main def main(): Unit =
  print(f(1.5))
